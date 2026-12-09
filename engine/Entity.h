#pragma once

#include <array>
#include <tuple>

namespace ECSEngine {

using EntityID = size_t;

// An ID plus a type name. Components live in EntityManager, not here; only it creates entities.
class Entity {
public:
    EntityID GetID() const { return mID; }

private:
    Entity() = default;
    Entity(EntityID eid, const std::string& name) : mID(eid), mType(name) {}
    EntityID mID;
    std::string mType;

    template <typename... T>
    friend class EntityManager;
};

}  // namespace ECSEngine
