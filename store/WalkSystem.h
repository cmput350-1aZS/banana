#pragma once

#include <cmath>
#include <random>
#include <string>

#include "ECSEngine.h"
#include "FacingComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "NavGrid.h"
#include "StunComponent.h"
#include "WalkerComponent.h"

// How far below a character's location (the middle of its picture) its feet are, in pixels.
const float kFeetBelow = 38;

// Walks every walker (shoppers and employees) along its route. With no route left, it picks a
// random open square as the goal and asks the grid for a route there. Otherwise it heads for the
// middle of the next square on the route, straight up, down, left or right at the walker's own
// speed. On arriving it snaps exactly onto the middle, so the next straight move starts lined up.
// It only sets velocity, so it runs before MovementSystem, which does the moving.
template <typename... Components>
class WalkSystem : public ECSEngine::System<Components...> {
public:
    // Keeps its own copy of the grid, so it doesn't depend on how long main's copy lives.
    explicit WalkSystem(const NavGrid& grid) : mGrid(grid), mRandom(std::random_device{}()) {}

    const std::string& GetName() const override {
        static const std::string name("WalkSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        float frameTime = engine->GetFrameTime();
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<WalkerComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id) ||
                !em.template HasComponent<ECSEngine::MovementComponent>(id)) {
                continue;
            }
            auto& walker = em.template GetComponent<WalkerComponent>(id);
            auto& loc = em.template GetComponent<ECSEngine::LocationComponent>(id).loc;
            auto& velocity = em.template GetComponent<ECSEngine::MovementComponent>(id).velocity;
            velocity = {0, 0};
            // A stunned walker stands still and keeps its route for when the stun ends.
            if (em.template HasComponent<ECSEngine::StunComponent>(id)) {
                continue;
            }
            float reach = walker.speed * frameTime;  // pixels this walker walks this frame

            // Route used up (or never made): pick a new goal and get a route from here to it.
            if (walker.step >= walker.route.size()) {
                int here = mGrid.SquareAt(loc.x, loc.y + kFeetBelow);
                walker.route = mGrid.FindRoute(here, mGrid.RandomOpen(mRandom));
                walker.step = 1;  // route[0] is the square it is standing on
                continue;
            }

            // How far the feet are from the middle of the next square.
            int next = walker.route[walker.step];
            float dx = mGrid.MiddleX(next) - loc.x;
            float dy = mGrid.MiddleY(next) - (loc.y + kFeetBelow);

            // Close enough to get there this frame: snap onto the middle and aim for the square
            // after it. Comparing with this frame's walk, not a fixed few pixels, means a slow
            // frame can't carry the walker past the middle.
            if (std::abs(dx) + std::abs(dy) <= reach) {
                loc.x = mGrid.MiddleX(next);
                loc.y = mGrid.MiddleY(next) - kFeetBelow;
                walker.step++;
                if (walker.step >= walker.route.size()) {
                    continue;  // reached the goal; a new one is picked next frame
                }
                next = walker.route[walker.step];
                dx = mGrid.MiddleX(next) - loc.x;
                dy = mGrid.MiddleY(next) - (loc.y + kFeetBelow);
            }

            // Routes only step up, down, left or right, so one of dx and dy is (about) zero. Each
            // direction also picks the facing spot (see FacingComponent: 0 down, 1 left, 2 right,
            // 3 up), so FacingSystem shows the right walking pictures.
            int facing;
            if (std::abs(dx) > std::abs(dy)) {
                if (dx > 0) {
                    velocity.x = walker.speed;  // right
                    facing = 2;
                } else {
                    velocity.x = -walker.speed;  // left
                    facing = 1;
                }
            } else {
                if (dy > 0) {
                    velocity.y = walker.speed;  // down
                    facing = 0;
                } else {
                    velocity.y = -walker.speed;  // up
                    facing = 3;
                }
            }
            if (em.template HasComponent<ECSEngine::FacingComponent>(id)) {
                em.template GetComponent<ECSEngine::FacingComponent>(id).facing = facing;
            }
        }
        return ECSEngine::kContinue;
    }

private:
    NavGrid mGrid;
    std::mt19937 mRandom;
};
