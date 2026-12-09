#pragma once

#include "Scene.h"

namespace ECSEngine {

// Moves each entity by velocity times the frame time. Runs after GravitySystem and before
// CollisionSystem.
template <typename... Components>
class MovementSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("MovementSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        for (auto& e : em) {
            auto id = e.GetID();
            if (em.IsValid(id)) {
                if (em.template HasComponent<MovementComponent>(id) &&
                    em.template HasComponent<LocationComponent>(id)) {
                    auto& movementComponent = em.template GetComponent<MovementComponent>(id);
                    auto& locationComponent = em.template GetComponent<LocationComponent>(id);

                    float frameTime = engine->GetFrameTime();
                    locationComponent.loc.x += movementComponent.velocity.x * frameTime;
                    locationComponent.loc.y += movementComponent.velocity.y * frameTime;
                }
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
