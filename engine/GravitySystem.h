#pragma once

#include "Keyboard.h"
#include "Scene.h"

namespace ECSEngine {

const float kFallMultiplier = 2.0;      // Gravity multiplier while falling (velocity.y > 0).
const float kFastFallMultiplier = 1.5;  // Extra multiplier while falling with Down held.
const float kWallSlideSpeed = 100.0f;   // Max downward velocity.y on a wall slide, in px/s.

// Adds gravity to velocity: stronger while falling, stronger again with Down held, and capped
// while pushing into a wall. Runs after InputSystem and before MovementSystem.
template <typename... Components>
class GravitySystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("GravitySystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        for (auto& e : em) {
            auto id = e.GetID();
            if (em.IsValid(id)) {
                if (em.template HasComponent<MovementComponent>(id) &&
                    em.template HasComponent<GravityComponent>(id)) {
                    auto& movementComponent = em.template GetComponent<MovementComponent>(id);
                    auto& gravityComponent = em.template GetComponent<GravityComponent>(id);

                    float frameTime = engine->GetFrameTime();
                    movementComponent.velocity.x += gravityComponent.acceleration.x * frameTime;

                    float pull = gravityComponent.acceleration.y;

                    bool sliding = false;

                    // Screen y points down, so positive velocity.y is falling.
                    if (movementComponent.velocity.y > 0) {
                        pull = pull * kFallMultiplier;

                        // Only entities with input (the player) can fast fall or wall slide.
                        if (em.template HasComponent<InputComponent>(id)) {
                            auto& inputComponent = em.template GetComponent<InputComponent>(id);
                            if (inputComponent.keydown[Key::Down]) {
                                pull = pull * kFastFallMultiplier;
                            }

                            if (em.template HasComponent<CollisionComponent>(id)) {
                                auto& collisionComponent =
                                    em.template GetComponent<CollisionComponent>(id);
                                // The wall flags are last frame's, since CollisionSystem runs
                                // later. A slide needs the key for the wall's side held.
                                if (collisionComponent.onLeftWall &&
                                    inputComponent.keydown[Key::Left]) {
                                    sliding = true;
                                }

                                if (collisionComponent.onRightWall &&
                                    inputComponent.keydown[Key::Right]) {
                                    sliding = true;
                                }
                            }
                        }
                    }
                    movementComponent.velocity.y += pull * frameTime;

                    // Cap after the pull is added, or the cap would be undone.
                    if (sliding && movementComponent.velocity.y > kWallSlideSpeed) {
                        movementComponent.velocity.y = kWallSlideSpeed;
                    }

                    // Replay only after the last play ends, or it would restart every frame.
                    if (sliding) {
                        auto& wallSound = engine->GetSoundManager().GetSound("wall");
                        if (wallSound.getStatus() != sf::Sound::Status::Playing) {
                            wallSound.play();
                        }
                    }
                }
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
