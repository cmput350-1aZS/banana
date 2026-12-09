#pragma once

#include "Scene.h"

namespace ECSEngine {

// Saves each entity's world-position box as previousCollisionBox. Runs before MovementSystem, so
// CollisionSystem can tell which side was hit after the move.
template <typename... Components>
class CollisionLateSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("CollisionLateSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* /*engine*/,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        for (auto& e : em) {
            auto id = e.GetID();
            if (em.IsValid(id)) {
                if (em.template HasComponent<CollisionComponent>(id) &&    em.template HasComponent<LocationComponent>(id)) {
                    auto& collisionComponent = em.template GetComponent<CollisionComponent>(id);
                    auto& locationComponent = em.template GetComponent<LocationComponent>(id);

                    collisionComponent.previousCollisionBox.topLeft.x = collisionComponent.collisionBox.topLeft.x + locationComponent.loc.x;
                    collisionComponent.previousCollisionBox.topLeft.y = collisionComponent.collisionBox.topLeft.y + locationComponent.loc.y;
                    collisionComponent.previousCollisionBox.width = collisionComponent.collisionBox.width;
                    collisionComponent.previousCollisionBox.height = collisionComponent.collisionBox.height;

                }
              
             
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
