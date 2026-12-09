#pragma once

#include <string>

#include "ECSEngine.h"
#include "EmployeeComponent.h"
#include "FacingComponent.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"

// Keeps each employee's sight cone (see EmployeeComponent::cone) on the employee and pointing the
// way it faces, so the player can see where it is looking. Drawing only: what an employee actually
// sees is decided in EmployeeChaseSystem. It runs after MovementSystem, so the cone sits where the
// employee ended up this frame.
template <typename... Components>
class VisionConeSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("VisionConeSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>*,
                                 ECSEngine::SceneView<Components...>* scene) override {
        // The cone picture points right. Sprites turn clockwise about their middle (y points down),
        // so each facing spot (0 down, 1 left, 2 right, 3 up) needs this many degrees.
        static const float kTurn[4] = {90, 180, 0, 270};

        auto& em = scene->GetEntityManager();
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<EmployeeComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id) ||
                !em.template HasComponent<ECSEngine::FacingComponent>(id)) {
                continue;
            }
            ECSEngine::EntityID cone = em.template GetComponent<EmployeeComponent>(id).cone;
            if (!em.IsValid(cone) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(cone) ||
                !em.template HasComponent<ECSEngine::SpriteComponent>(cone)) {
                continue;
            }
            em.template GetComponent<ECSEngine::LocationComponent>(cone).loc =
                em.template GetComponent<ECSEngine::LocationComponent>(id).loc;
            int facing = em.template GetComponent<ECSEngine::FacingComponent>(id).facing;
            em.template GetComponent<ECSEngine::SpriteComponent>(cone).rotation = kTurn[facing];
        }
        return ECSEngine::kContinue;
    }
};
