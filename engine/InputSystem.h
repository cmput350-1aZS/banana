#pragma once

#include "Keyboard.h"
#include "Scene.h"

namespace ECSEngine {

// Speeds are in px/s. Accelerations are px/s gained per frame, and durations are in frames.
const float kMaxRunVelocity = 350;  // Top left/right run speed.
const float kDashVelocity = 1100;   // Sideways speed during a dash.
const float kJumpVelocity = 600;    // Upward speed set by a jump.
const float kGroundRunAcceleration =
    30;                                  // Run speed gained per frame on the ground.
const float kAirRunAcceleration = 20;    // Run speed gained per frame in the air.
const float kDashInterval = 60;          // Frames required between two dashes.
const float kJumpCutVelocity = 150.0f;   // Max upward speed once Z is released.
const float kWallJumpVelocity = 650.0f;  // Upward speed set by a wall jump.
const float kWallJumpPush = 350.0f;      // Speed away from the wall set by a wall jump.
const int kDashDuration = 15;            // Frames a dash lasts; vertical speed is held at 0.

// Turns held keys into velocity changes: run, jump, wall jump, variable jump height and dash.
// Runs after CollisionLateSystem and before GravitySystem. "First pressed" means down in keydown
// and up in lastKeydown.
template <typename... Components>
class InputSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("InputSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        for (auto& e : em) {
            auto id = e.GetID();
            if (em.IsValid(id)) {
                if (em.template HasComponent<InputComponent>(id) &&
                    em.template HasComponent<MovementComponent>(id) &&
                    em.template HasComponent<CollisionComponent>(id)) {
                    auto& inputComponent = em.template GetComponent<InputComponent>(id);
                    auto& movementComponent = em.template GetComponent<MovementComponent>(id);
                    auto& collisionComponent = em.template GetComponent<CollisionComponent>(id);

                    bool dashing = inputComponent.lastDash < kDashDuration;

                    if (dashing) {
                        movementComponent.velocity.y = 0;
                    }

                    if (!dashing) {
                        float acceleration;

                        if (collisionComponent.onGround) {
                            acceleration = kGroundRunAcceleration;
                        } else {
                            acceleration = kAirRunAcceleration;
                        }

                        if (inputComponent.keydown[Key::Right]) {
                            movementComponent.velocity.x += acceleration;
                            inputComponent.facing = 1;
                        }

                        if (inputComponent.keydown[Key::Left]) {
                            movementComponent.velocity.x -= acceleration;
                            inputComponent.facing = -1;
                        }

                        if (!inputComponent.keydown[Key::Right] &&
                            !inputComponent.keydown[Key::Left]) {
                            movementComponent.velocity.x = 0;
                        }

                        if (movementComponent.velocity.x > kMaxRunVelocity) {
                            movementComponent.velocity.x = kMaxRunVelocity;
                        }

                        if (movementComponent.velocity.x < -kMaxRunVelocity) {
                            movementComponent.velocity.x = -kMaxRunVelocity;
                        }
                    }

                    // Screen y points down, so up is negative.
                    if (inputComponent.keydown[Key::Z] && !inputComponent.lastKeydown[Key::Z] &&
                        collisionComponent.onGround) {
                        movementComponent.velocity.y = -kJumpVelocity;
                        engine->GetSoundManager().GetSound("jump").play();
                    }

                    // Wall jumps need a fresh Z press while falling into the wall and holding
                    // the key for its side. The wall flags are last frame's, since
                    // CollisionSystem runs later.
                    if (inputComponent.keydown[Key::Z] && !inputComponent.lastKeydown[Key::Z] &&
                        !collisionComponent.onGround && movementComponent.velocity.y > 0 &&
                        collisionComponent.onLeftWall && inputComponent.keydown[Key::Left]) {
                        movementComponent.velocity.y = -kWallJumpVelocity;
                        movementComponent.velocity.x = kWallJumpPush;
                    }

                    if (inputComponent.keydown[Key::Z] && !inputComponent.lastKeydown[Key::Z] &&
                        !collisionComponent.onGround && movementComponent.velocity.y > 0 &&
                        collisionComponent.onRightWall && inputComponent.keydown[Key::Right]) {
                        movementComponent.velocity.y = -kWallJumpVelocity;
                        movementComponent.velocity.x = -kWallJumpPush;
                    }

                    // Releasing Z early cuts the jump short.
                    if (!inputComponent.keydown[Key::Z] &&
                        movementComponent.velocity.y < -kJumpCutVelocity) {
                        movementComponent.velocity.y = -kJumpCutVelocity;
                    }

                    inputComponent.lastDash += 1;
                    if (inputComponent.keydown[Key::C] &&
                        inputComponent.lastDash >= kDashInterval &&
                        !inputComponent.lastKeydown[Key::C]) {
                        // Dash the way the player last faced, even with no arrow held.
                        movementComponent.velocity.x = kDashVelocity * inputComponent.facing;
                        inputComponent.lastDash = 0;
                    }

                    // Must stay after the checks above, which compare against last frame's keys.
                    inputComponent.lastKeydown = inputComponent.keydown;
                }
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
