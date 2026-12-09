#pragma once

#include <cmath>
#include <string>
#include <vector>

#include "ECSEngine.h"
#include "EmployeeComponent.h"
#include "FacingComponent.h"
#include "LocationComponent.h"
#include "NavGrid.h"
#include "RunComponent.h"
#include "WalkSystem.h"
#include "WalkerComponent.h"

// Whether a point dx, dy px away (y down) is inside a character's sight cone. facing is 0 down,
// 1 left, 2 right or 3 up. The cone's edge is where side = forward * tan(half the angle); behind
// the character is never inside.
inline bool InSightCone(int facing, float dx, float dy) {
    // The direction of each facing, in FacingComponent's order.
    static const float dirX[4] = {0, -1, 1, 0};
    static const float dirY[4] = {1, 0, 0, -1};
    static const float edge = std::tan(kSightConeDegrees / 2 * 3.14159265f / 180);
    float forward = dx * dirX[facing] + dy * dirY[facing];
    float side = std::abs(dx * dirY[facing] - dy * dirX[facing]);
    return side <= forward * edge;
}

// Decides which employees chase the player and steers them. An employee sees the player within
// kSightRange, inside its sight cone and with no shelf between; kGiveUpSeconds without seeing ends
// the chase. A chaser walks faster and re-routes when the player changes square. Runs before
// WalkSystem.
template <typename... Components>
class EmployeeChaseSystem : public ECSEngine::System<Components...> {
public:
    explicit EmployeeChaseSystem(const NavGrid& grid) : mGrid(grid) {}

    const std::string& GetName() const override {
        static const std::string name("EmployeeChaseSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        // Find the player: the only entity with a RunComponent. Its clock sets employee speed.
        bool foundPlayer = false;
        ECSEngine::Point2D player{0, 0};
        float timeLeft = kRunSeconds;
        for (auto& e : em) {
            auto id = e.GetID();
            if (em.IsValid(id) && em.template HasComponent<RunComponent>(id) &&
                em.template HasComponent<ECSEngine::LocationComponent>(id)) {
                player = em.template GetComponent<ECSEngine::LocationComponent>(id).loc;
                timeLeft = em.template GetComponent<RunComponent>(id).timeLeft;
                foundPlayer = true;
                break;
            }
        }
        if (!foundPlayer) {
            return ECSEngine::kContinue;
        }
        int playerSquare = mGrid.SquareAt(player.x, player.y + kFeetBelow);
        float wanderSpeed = kEmployeeSpeed + kEmployeeSpeedRise * (1 - timeLeft / kRunSeconds);

        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<EmployeeComponent>(id) ||
                !em.template HasComponent<WalkerComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id)) {
                continue;
            }
            auto& employee = em.template GetComponent<EmployeeComponent>(id);
            auto& walker = em.template GetComponent<WalkerComponent>(id);
            const auto& loc = em.template GetComponent<ECSEngine::LocationComponent>(id).loc;

            // The shelf check runs feet to feet because the grid's squares are floor. A stun does
            // not stop an employee seeing. Without a FacingComponent it can't see at all.
            float dx = player.x - loc.x;
            float dy = player.y - loc.y;
            bool sees = em.template HasComponent<ECSEngine::FacingComponent>(id) &&
                        std::hypot(dx, dy) <= kSightRange &&
                        InSightCone(em.template GetComponent<ECSEngine::FacingComponent>(id).facing,
                                    dx, dy) &&
                        mGrid.LineClear(loc.x, loc.y + kFeetBelow, player.x,
                                        player.y + kFeetBelow);
            if (sees) {
                employee.chasing = true;
                employee.lostFor = 0;
            } else if (employee.chasing) {
                employee.lostFor += engine->GetFrameTime();
                if (employee.lostFor >= kGiveUpSeconds) {
                    // Gives up: finishes its route, then WalkSystem picks random goals.
                    employee.chasing = false;
                    employee.lostFor = 0;
                }
            }
            walker.speed = employee.chasing ? wanderSpeed + kChaseSpeedBoost : wanderSpeed;

            // Re-route when the route is used up or ends away from the player. Starting from
            // route[step], the square it is heading for, avoids turning around mid-square.
            if (!employee.chasing ||
                (walker.step < walker.route.size() && walker.route.back() == playerSquare)) {
                continue;
            }
            int start = walker.step < walker.route.size()
                            ? walker.route[walker.step]
                            : mGrid.SquareAt(loc.x, loc.y + kFeetBelow);
            std::vector<int> route = mGrid.FindRoute(start, playerSquare);
            // Empty when the player's square is unreachable: keep the old route and retry.
            if (!route.empty()) {
                walker.route = route;
                walker.step = 0;
            }
        }
        return ECSEngine::kContinue;
    }

private:
    NavGrid mGrid;
};
