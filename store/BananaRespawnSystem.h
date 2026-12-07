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

// Counts every banana timer down. When one runs out, a new banana appears on a random empty spot
// other than the one the grabbed banana came from, and the timer is deleted.
template <typename... Components>
class BananaRespawnSystem : public ECSEngine::System<Components...> {
public:
    BananaRespawnSystem(std::vector<ECSEngine::EntityID> spots, ECSEngine::SpriteID bananaPicture,
                        std::uint8_t layer)
        : mSpots(spots),
          mBanana(bananaPicture, ECSEngine::Rect{{0, 0}, 48, 48}, true, layer),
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
            std::vector<ECSEngine::EntityID> empty;
            for (auto spot : mSpots) {
                if (spot != timer.takenFrom &&
                    !em.template HasComponent<ECSEngine::SpriteComponent>(spot)) {
                    empty.push_back(spot);
                }
            }
            if (!empty.empty()) {
                std::uniform_int_distribution<std::size_t> pick(0, empty.size() - 1);
                em.AddComponent(empty[pick(mRandom)], mBanana);
            }
            // Removing doesn't change the list the loop walks: it only marks the entity invalid.
            em.RemoveEntity(id);
        }
        return ECSEngine::kContinue;
    }

private:
    std::vector<ECSEngine::EntityID> mSpots;  // every banana spot, full or empty
    ECSEngine::SpriteComponent mBanana;       // copied onto a spot to put a banana there
    std::mt19937 mRandom;
};
