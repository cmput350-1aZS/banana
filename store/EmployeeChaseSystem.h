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

// Whether a point dx, dy away (pixels, y pointing down) is inside a character's sight cone: within
// half of kSightConeDegrees either side of the way it faces. facing must be 0 down, 1 left,
// 2 right or 3 up: employees never face diagonally, because routes only step up, down, left or
// right. forward is how far the point is ahead along the facing direction, side how far off to one
// side. At the cone's edge, side = forward x tan(half the angle) (at 60 degrees, tan 30 = 0.58),
// so "inside" means side is at most that. Behind (forward below 0) is never inside.
inline bool InSightCone(int facing, float dx, float dy) {
    // The direction arrow of each facing spot, in FacingComponent's order.
    static const float dirX[4] = {0, -1, 1, 0};
    static const float dirY[4] = {1, 0, 0, -1};
    static const float edge = std::tan(kSightConeDegrees / 2 * 3.14159265f / 180);
    float forward = dx * dirX[facing] + dy * dirY[facing];
    float side = std::abs(dx * dirY[facing] - dy * dirX[facing]);
    return side <= forward * edge;
}

// Decides which employees chase the player, and steers the chasers. An employee sees the player
// when the player is within kSightRange and inside its sight cone, with no shelf in between.
// Seeing starts a chase; after kGiveUpSeconds without seeing, it gives up and wanders again. A
// chaser walks faster and its route is replaced with one to the player's square whenever the
// player moves to another square. WalkSystem still does the walking, so this runs before it.
template <typename... Components>
class EmployeeChaseSystem : public ECSEngine::System<Components...> {
public:
    // Keeps its own copy of the grid, like WalkSystem.
    explicit EmployeeChaseSystem(const NavGrid& grid) : mGrid(grid) {}

    const std::string& GetName() const override {
        static const std::string name("EmployeeChaseSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        // Find the player: the only entity with a RunComponent. Its clock sets how fast employees
        // walk.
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
        // The share of the run used up, 0 at the start and 1 at closing time, picks the wander
        // speed in between (e.g. 2:30 left = 0.5 = 230 px/s).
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

            // Seeing: the player is close enough, in front, and not behind a shelf. The shelf check
            // runs from feet to feet, because the grid's squares are floor. A stun doesn't pause
            // this (decided 2026-12-08). Without a FacingComponent it can't see at all.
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
                    // Gives up. It finishes its current route, then WalkSystem picks random goals.
                    employee.chasing = false;
                    employee.lostFor = 0;
                }
            }
            walker.speed = employee.chasing ? wanderSpeed + kChaseSpeedBoost : wanderSpeed;

            // A chaser needs a new route when it has none left or its route ends somewhere the
            // player no longer is. The new route starts at the square it is already heading for
            // (route[step]), so it never turns around mid-square; with no route left it starts
            // where it stands. Step 0 is that start square, which WalkSystem walks onto first.
            if (!employee.chasing ||
                (walker.step < walker.route.size() && walker.route.back() == playerSquare)) {
                continue;
            }
            int start = walker.step < walker.route.size()
                            ? walker.route[walker.step]
                            : mGrid.SquareAt(loc.x, loc.y + kFeetBelow);
            std::vector<int> route = mGrid.FindRoute(start, playerSquare);
            // Empty when the player's square can't be reached (say, a square a shelf box touches):
            // then it keeps its old route and tries again next frame.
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
