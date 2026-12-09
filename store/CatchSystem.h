#pragma once

#include <cmath>
#include <string>

#include "BananaBagComponent.h"
#include "ECSEngine.h"
#include "EmployeeComponent.h"
#include "LocationComponent.h"
#include "RunComponent.h"
#include "StunComponent.h"

// Where the player starts a run and goes back to when caught: just inside the front door.
const ECSEngine::Point2D kEntrance{940, 256};
// How close an employee must be to catch the player, in px, between the two locations.
const float kCatchDistance = 40;

// Costs the player a life, all bananas and a trip back to kEntrance when an unstunned employee
// gets within kCatchDistance, and ends every chase. Runs after MovementSystem.
template <typename... Components>
class CatchSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("CatchSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>*,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        // Find the player: the only entity with a RunComponent.
        ECSEngine::EntityID player{};
        bool foundPlayer = false;
        for (auto& e : em) {
            auto id = e.GetID();
            if (em.IsValid(id) && em.template HasComponent<RunComponent>(id) &&
                em.template HasComponent<ECSEngine::LocationComponent>(id)) {
                player = id;
                foundPlayer = true;
                break;
            }
        }
        if (!foundPlayer) {
            return ECSEngine::kContinue;
        }
        auto& run = em.template GetComponent<RunComponent>(player);
        if (run.lives <= 0) {
            return ECSEngine::kContinue;
        }
        auto& playerLoc = em.template GetComponent<ECSEngine::LocationComponent>(player).loc;

        bool caught = false;
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<EmployeeComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id) ||
                em.template HasComponent<ECSEngine::StunComponent>(id)) {
                continue;
            }
            const auto& loc = em.template GetComponent<ECSEngine::LocationComponent>(id).loc;
            if (std::hypot(playerLoc.x - loc.x, playerLoc.y - loc.y) <= kCatchDistance) {
                caught = true;
                break;  // one catch costs one life, however many employees are touching
            }
        }
        if (!caught) {
            return ECSEngine::kContinue;
        }

        run.lives--;
        playerLoc = kEntrance;
        if (em.template HasComponent<BananaBagComponent>(player)) {
            em.template GetComponent<BananaBagComponent>(player).held = 0;
        }
        for (auto& e : em) {
            auto id = e.GetID();
            if (em.IsValid(id) && em.template HasComponent<EmployeeComponent>(id)) {
                auto& employee = em.template GetComponent<EmployeeComponent>(id);
                employee.chasing = false;
                employee.lostFor = 0;
            }
        }
        return ECSEngine::kContinue;
    }
};
