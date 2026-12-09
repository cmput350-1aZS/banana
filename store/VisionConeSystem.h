#pragma once

#include <string>

#include "ECSEngine.h"
#include "EmployeeComponent.h"
#include "FacingComponent.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"

// Keeps each employee's sight cone on the employee, turned the way it faces, and its "!" above
// its head, shown only while chasing. Drawing only: EmployeeChaseSystem works out what an
// employee sees. Runs after MovementSystem.
template <typename... Components>
class VisionConeSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("VisionConeSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>*,
                                 ECSEngine::SceneView<Components...>* scene) override {
        // The cone picture points right and sprites rotate clockwise (y points down), so these are
        // the degrees for facing 0 down, 1 left, 2 right, 3 up.
        static const float kTurn[4] = {90, 180, 0, 270};

        auto& em = scene->GetEntityManager();
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<EmployeeComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id) ||
                !em.template HasComponent<ECSEngine::FacingComponent>(id)) {
                continue;
            }
            const auto& employee = em.template GetComponent<EmployeeComponent>(id);
            const auto& loc = em.template GetComponent<ECSEngine::LocationComponent>(id).loc;
            if (em.IsValid(employee.mark) &&
                em.template HasComponent<ECSEngine::LocationComponent>(employee.mark) &&
                em.template HasComponent<ECSEngine::SpriteComponent>(employee.mark)) {
                em.template GetComponent<ECSEngine::LocationComponent>(employee.mark).loc = loc;
                em.template GetComponent<ECSEngine::SpriteComponent>(employee.mark).visible =
                    employee.chasing;
            }

            ECSEngine::EntityID cone = employee.cone;
            if (!em.IsValid(cone) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(cone) ||
                !em.template HasComponent<ECSEngine::SpriteComponent>(cone)) {
                continue;
            }
            em.template GetComponent<ECSEngine::LocationComponent>(cone).loc = loc;
            int facing = em.template GetComponent<ECSEngine::FacingComponent>(id).facing;
            em.template GetComponent<ECSEngine::SpriteComponent>(cone).rotation = kTurn[facing];
        }
        return ECSEngine::kContinue;
    }
};
