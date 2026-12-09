#pragma once

#include <string>
#include <vector>

#include "InputComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "ParticleComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"

// Leaves pale see-through copies of every dashing entity (only the player has an
// InputComponent) behind it, drawn with the "ghost" shader. Runs after TopDownInputSystem, which
// starts dashes, and before MovementSystem, so the first copy is left where the dash begins.
template <typename... Components>
class DashAfterimageSystem : public ECSEngine::System<Components...> {
public:
    // dashFrames is passed in because main.cpp owns the dash numbers.
    explicit DashAfterimageSystem(int dashFrames) : mDashFrames(dashFrames) {}

    const std::string& GetName() const override {
        static const std::string name("DashAfterimageSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* /*engine*/,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        // Copies are made after the loop; creating entities while iterating can break it.
        std::vector<Afterimage> copies;
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<ECSEngine::InputComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id) ||
                !em.template HasComponent<ECSEngine::MovementComponent>(id) ||
                !em.template HasComponent<ECSEngine::SpriteComponent>(id)) {
                continue;
            }
            int lastDash = em.template GetComponent<ECSEngine::InputComponent>(id).lastDash;
            const auto& velocity =
                em.template GetComponent<ECSEngine::MovementComponent>(id).velocity;
            // A dash stopped by a wall leaves no more copies, so they don't stack on one spot.
            bool moving = velocity.x != 0.0f || velocity.y != 0.0f;
            // Every second frame spaces the copies about 37 px apart at dash speed.
            if (lastDash >= mDashFrames || lastDash % 2 != 0 || !moving) {
                continue;
            }
            const auto& sprite = em.template GetComponent<ECSEngine::SpriteComponent>(id);
            const auto& loc = em.template GetComponent<ECSEngine::LocationComponent>(id).loc;
            // 1 px higher so it sorts behind the player when their bottom edges are level.
            copies.push_back({{loc.x, loc.y - 1.0f}, sprite.textureID, sprite.bounds});
        }

        for (const auto& copy : copies) {
            auto ghost = em.CreateEntity("afterimage");
            em.AddComponent(ghost, ECSEngine::LocationComponent{copy.loc});
            // Layer 10, like people, so shelves in front of it still cover it.
            ECSEngine::SpriteComponent sprite(copy.picture, copy.bounds, true, 10);
            sprite.shaderName = "ghost";
            em.AddComponent(ghost, sprite);
            // ParticleSystem removes it after 0.2 s, oldest first, so the trail shrinks away.
            em.AddComponent(ghost, ECSEngine::ParticleComponent{0.2f});
        }
        return ECSEngine::kContinue;
    }

private:
    struct Afterimage {
        ECSEngine::Point2D loc;
        ECSEngine::SpriteID picture;
        ECSEngine::Rect bounds;
    };

    int mDashFrames;
};
