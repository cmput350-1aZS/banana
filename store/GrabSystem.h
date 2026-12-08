
#pragma once

#include <algorithm>
#include <array>
#include <string>
#include <vector>

#include "BananaBagComponent.h"
#include "BananaTimerComponent.h"
#include "ECSEngine.h"
#include "Keyboard.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"

// How far the player can reach to grab, from the centre of their body to the centre of the
// banana, in pixels. Spots 6 and 11 are deep in their shelves: the closest the player can get is
// 120, so this must stay above that.
const float kGrabReach = 128;

// When E is pressed, every entity with a BananaBagComponent that isn't full takes the nearest
// banana within kGrabReach. A banana is an entity whose SpriteComponent shows one of the four
// banana pictures. Taking it removes that SpriteComponent, so its spot becomes empty.
template <typename... Components>
class GrabSystem : public ECSEngine::System<Components...> {
public:
    explicit GrabSystem(std::array<ECSEngine::SpriteID, 4> bananaPictures)
        : mBananaPictures(bananaPictures) {}

    const std::string& GetName() const override {
        static const std::string name("GrabSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        // Only a new press counts, so holding E down grabs one banana, not one every frame.
        bool eIsDown = engine->GetKeys()[ECSEngine::Key::E];
        bool pressed = eIsDown && !mEWasDown;
        mEWasDown = eIsDown;
        if (!pressed) {
            return ECSEngine::kContinue;
        }

        auto& em = scene->GetEntityManager();
        // The spots emptied this frame. Their timers are made after the loop, because making an
        // entity while looping over the entities can break the loop.
        std::vector<ECSEngine::EntityID> emptied;
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<BananaBagComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id)) {
                continue;
            }
            auto& bag = em.template GetComponent<BananaBagComponent>(id);
            if (bag.held >= kMaxBananas) {
                continue;
            }

            // Centre of the player's body: the middle of its 44 x 48 collision box at (10, 16).
            const auto& at = em.template GetComponent<ECSEngine::LocationComponent>(id).loc;
            float x = at.x + 32;
            float y = at.y + 40;

            // Compare squared distances, so no square root is needed.
            ECSEngine::EntityID nearest = id;  // still id afterwards = no banana in reach
            float nearestDistance2 = kGrabReach * kGrabReach;
            for (auto& other : em) {
                auto oid = other.GetID();
                if (!em.IsValid(oid) ||
                    !em.template HasComponent<ECSEngine::SpriteComponent>(oid) ||
                    !em.template HasComponent<ECSEngine::LocationComponent>(oid)) {
                    continue;
                }

                const auto& sprite =
                    em.template GetComponent<ECSEngine::SpriteComponent>(oid);

                // Check whether this sprite is one of the four collectible banana pictures.
                if (std::find(mBananaPictures.begin(), mBananaPictures.end(),
                              sprite.textureID) == mBananaPictures.end()) {
                    continue;
                }

                // A banana is 48 x 48, so its centre is 24 in from its top-left corner.
                const auto& b = em.template GetComponent<ECSEngine::LocationComponent>(oid).loc;
                float dx = b.x + sprite.bounds.width / 2.0f - x;
                float dy = b.y + sprite.bounds.height / 2.0f - y;
                float distance2 = dx * dx + dy * dy;
                if (distance2 <= nearestDistance2) {
                    nearest = oid;
                    nearestDistance2 = distance2;
                }
            }

            if (nearest != id) {
                em.template RemoveComponent<ECSEngine::SpriteComponent>(nearest);
                bag.held++;
                emptied.push_back(nearest);
            }
        }

        // Each grab starts its own wait for a new banana.
        for (auto spot : emptied) {
            ECSEngine::EntityID timer = em.CreateEntity("banana timer");
            em.AddComponent(timer, BananaTimerComponent{kBananaRespawnSeconds, spot});
        }

        return ECSEngine::kContinue;
    }

private:
    std::array<ECSEngine::SpriteID, 4> mBananaPictures;
    bool mEWasDown = false;
};
