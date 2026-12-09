#pragma once

#include <string>
#include <vector>

#include "EmployeeComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "ParticleSystem.h"
#include "Scene.h"
#include "WalkSystem.h"

// Kicks up dust at the feet of every employee that is chasing and moving. One shared timer
// paces the puffs for all of them. Runs after WalkSystem, which zeroes a stunned walker's
// velocity, so a stunned chaser makes no dust.
template <typename... Components>
class ChaseDustSystem : public ECSEngine::System<Components...> {
public:
    explicit ChaseDustSystem(ECSEngine::SpriteID dustPicture) : mDustPicture(dustPicture) {}

    const std::string& GetName() const override {
        static const std::string name("ChaseDustSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        mSecondsToNextPuff -= engine->GetFrameTime();
        if (mSecondsToNextPuff > 0.0f) {
            return ECSEngine::kContinue;
        }
        mSecondsToNextPuff = kSecondsBetweenPuffs;

        auto& em = scene->GetEntityManager();
        // Puffs are made after the loop; creating entities while iterating can break it.
        std::vector<ECSEngine::Point2D> feet;
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<EmployeeComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id) ||
                !em.template HasComponent<ECSEngine::MovementComponent>(id)) {
                continue;
            }
            const auto& velocity =
                em.template GetComponent<ECSEngine::MovementComponent>(id).velocity;
            bool moving = velocity.x != 0.0f || velocity.y != 0.0f;
            if (!em.template GetComponent<EmployeeComponent>(id).chasing || !moving) {
                continue;
            }
            const auto& loc = em.template GetComponent<ECSEngine::LocationComponent>(id).loc;
            feet.push_back({loc.x, loc.y + kFeetBelow});
        }

        // One still 16 px puff per chaser, lasting 0.5 s, on layer 2: above the floor (1) and
        // below every person and shelf (10 and up).
        for (const auto& centre : feet) {
            ECSEngine::SpawnBurst(em, centre, mDustPicture, 1, 0.0f, 0.5f, 16.0f, 2);
        }
        return ECSEngine::kContinue;
    }

private:
    static constexpr float kSecondsBetweenPuffs = 0.1f;

    ECSEngine::SpriteID mDustPicture;
    float mSecondsToNextPuff = 0.0f;
};
