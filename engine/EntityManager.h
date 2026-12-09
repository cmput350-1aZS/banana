#pragma once

#include <array>
#include <cassert>
#include <iostream>
#include <limits>
#include <type_traits>
#include <vector>

#include "Component.h"
#include "Entity.h"

namespace ECSEngine {

/**
 * @brief Owns every entity and every component in the engine.
 *
 * Each type in Components gets its own ComponentStorage.
 *  - An EntityID is the entity's position in an internal vector. IDs are never reused, so a
 *    removed entity leaves an invalid gap; check IsValid() before using a stored ID.
 *  - References from GetComponent() and GetComponentStorage() point into vectors inside the
 *    manager. The next AddComponent() of the same type may move them.
 */
template <typename... Components>
class EntityManager {
public:
    // Slot-table value meaning the entity has no component of that type.
    static constexpr size_t kNullComponent = std::numeric_limits<size_t>::max();

    /** @brief Creates an entity with no components. IDs count up from 0. */
    [[nodiscard]] EntityID CreateEntity(const std::string& name) {
        auto newId = mEntities.size();
        Entity newEntity(newId, name);
        mEntities.push_back(newEntity);
        mValid.push_back(true);

        std::array<size_t, sizeof...(Components)> row;
        row.fill(kNullComponent);
        mSlots.push_back(row);

        return newId;
    }

    /** @brief Removes the entity's components and marks it invalid. Its ID is never reused. */
    void RemoveEntity(EntityID entity) {
        assert(entity < mEntities.size());
        (RemoveIfPresent<Components>(entity), ...);
        mValid[entity] = false;
    }

    /** @brief False for a removed entity; loops over the entities use it to skip the gaps. */
    bool IsValid(EntityID entity) const {
        assert(entity < mEntities.size());
        return mValid[entity];
    }

    /**
     * @brief Gives the entity a copy of a component, reusing a freed slot if there is one.
     *
     * The entity must not already have a T. This is not checked, and adding twice orphans the
     * old component. May invalidate references to T components.
     */
    template <typename T>
    void AddComponent(EntityID entity, T component) {
        assert(entity < mEntities.size());
        auto& storage = std::get<ComponentStorage<T>>(mStorages);

        if (!storage.mFreeList.empty()) {
            auto slot = storage.mFreeList.back();
            storage.mFreeList.pop_back();
            storage.mStorage[slot] = component;
            storage.mValid[slot] = true;
            mSlots[entity][IndexOf<T>()] = slot;

        } else {
            auto newPosition = storage.mStorage.size();
            storage.mStorage.push_back(component);
            mSlots[entity][IndexOf<T>()] = newPosition;
            storage.mValid.push_back(true);
        }
    }

    /**
     * @brief Takes the T away from the entity, which must have one (asserted).
     *
     * The slot is marked invalid and reused by a later AddComponent<T>(). The data is not erased
     * and the vector does not shrink.
     */
    template <typename T>
    void RemoveComponent(EntityID entity) {
        assert(entity < mEntities.size());
        assert(HasComponent<T>(entity));
        auto& storage = std::get<ComponentStorage<T>>(mStorages);
        auto slot = mSlots[entity][IndexOf<T>()];
        storage.mValid[slot] = false;
        storage.mFreeList.push_back(slot);
        mSlots[entity][IndexOf<T>()] = kNullComponent;
    }

    /** @brief Tells whether an entity has a component of type T. */
    template <typename T>
    bool HasComponent(EntityID entity) const {
        assert(entity < mEntities.size());
        if (mSlots[entity][IndexOf<T>()] != kNullComponent) {
            return true;
        }

        return false;
    }

    /**
     * @brief Returns the entity's T for in-place access. The entity must have one (asserted).
     *
     * The reference is only valid until the next AddComponent<T>(); do not store it.
     */
    template <typename T>
    T& GetComponent(EntityID entity) {
        assert(entity < mEntities.size());
        assert(HasComponent<T>(entity));
        auto& storage = std::get<ComponentStorage<T>>(mStorages);
        auto slot = mSlots[entity][IndexOf<T>()];
        return storage.mStorage[slot];
    }

    /**
     * @brief Gives access to every T, for systems that loop over one component type.
     *
     * An item's position in mStorage is its slot, not the entity ID. Skip positions where
     * mValid is false. Same lifetime rule as GetComponent().
     */
    template <typename T>
    ComponentStorage<T>& GetComponentStorage() {
        return std::get<ComponentStorage<T>>(mStorages);
    }

    // Iteration visits every entity in ID order, removed ones included.
    using tEntity = std::vector<Entity>;
    using const_iterator = tEntity::const_iterator;
    const_iterator cbegin() const { return mEntities.begin(); }
    const_iterator cend() const { return mEntities.end(); }
    const_iterator begin() { return mEntities.begin(); }
    const_iterator end() { return mEntities.end(); }

private:
    std::vector<Entity> mEntities;
    std::vector<bool> mValid;
    std::tuple<ComponentStorage<Components>...> mStorages;

    // Where each entity's components live: row n is entity n, with one column per component type.
    // A cell is a position in that type's storage, or kNullComponent if the entity has none.
    std::vector<std::array<size_t, sizeof...(Components)>> mSlots;

    // Column of type T in the slot table, or kNullComponent if T is not in Components.
    template <typename T>
    static constexpr size_t IndexOf() {
        std::array<bool, sizeof...(Components)> matches = {std::is_same_v<T, Components>...};

        for (size_t i = 0; i < matches.size(); ++i) {
            if (matches[i]) {
                return i;
            }
        }

        return kNullComponent;
    }

    // RemoveComponent<T>() that does nothing if the entity has no T. Used by RemoveEntity().
    template <typename T>
    void RemoveIfPresent(EntityID entity) {
        if (HasComponent<T>(entity)) {
            RemoveComponent<T>(entity);
        }
    }
};

}  // namespace ECSEngine
