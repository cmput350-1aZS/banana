
#pragma once

#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "BananaTimerComponent.h"
#include "ECSEngine.h"
#include "MathUtil.h"
#include "SpriteComponent.h"

// Stores the entity ID and the banana picture belonging to each spot.
struct BananaSpot {
    ECSEngine::EntityID id;
    ECSEngine::SpriteComponent banana;
};

// Counts every banana timer down. When one runs out, a new banana appears on a random empty spot
// other than the one the grabbed banana came from, and the timer is deleted.
template <typename... Components>
class BananaRespawnSystem : public ECSEngine::System<Components...> {
public:
    BananaRespawnSystem(std::vector<BananaSpot> spots)
        : mSpots(spots),
          mRandom(std::random_device{}()) {}

    const std::string& GetName() const override {
        static const std::string name("BananaRespawnSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        float frameTime = engine->GetFrameTime();

        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<BananaTimerComponent>(id)) {
                continue;
            }

            auto& timer = em.template GetComponent<BananaTimerComponent>(id);
            timer.secondsLeft -= frameTime;

            if (timer.secondsLeft > 0) {
                continue;
            }

            // Built fresh each time, so it is always right: a spot with no picture is empty.
            std::vector<const BananaSpot*> empty;

            for (const auto& spot : mSpots) {
                if (spot.id != timer.takenFrom &&
                    em.IsValid(spot.id) &&
                    !em.template HasComponent<ECSEngine::SpriteComponent>(spot.id)) {
                    empty.push_back(&spot);
                }
            }

            if (!empty.empty()) {
                std::uniform_int_distribution<std::size_t> pick(0, empty.size() - 1);

                const BananaSpot& destination = *empty[pick(mRandom)];

                // Use the picture assigned to this specific spot.
                em.AddComponent(destination.id, destination.banana);
            }

            // Removing doesn't change the list the loop walks: it only marks the entity invalid.
            em.RemoveEntity(id);
        }

        return ECSEngine::kContinue;
    }

private:
    std::vector<BananaSpot> mSpots;  // every banana spot, full or empty
    std::mt19937 mRandom;
};
