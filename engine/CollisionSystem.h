#pragma once

#include <MovementComponent.h>

#include <cmath>

#include "CameraShakeComponent.h"
#include "InputComponent.h"
#include "RespawnComponent.h"
#include "Scene.h"
#include "ScoreComponent.h"

namespace ECSEngine {

const float kBounceKeep = 0.7f;       // Fraction of speed a star keeps when it bounces.
const float kShakeMinSpeed = 400.0f;  // Slowest hit that shakes the screen, in px/s.
const float kShakeScale = 0.01f;      // Shake size in px per px/s of hit speed.
const int kShakeFrames = 8;           // Frames a shake lasts.

/**
 * @brief Tests whether two world-space boxes share area; touching edges do not count.
 */
inline bool Overlaps(const Rect& a, const Rect& b) {
    if (a.topLeft.x + a.width <= b.topLeft.x) {
        return false;
    } else if (a.topLeft.y + a.height <= b.topLeft.y) {
        return false;
    } else if (a.topLeft.x >= b.topLeft.x + b.width) {
        return false;
    } else if (a.topLeft.y >= b.topLeft.y + b.height) {
        return false;
    }

    return true;
}

// Resolves collisions after MovementSystem. A moving entity that overlaps another box is pushed
// out on the side it came from, found from previousCollisionBox (saved by CollisionLateSystem):
// landing sets onGround, a ceiling hit onCeiling, and a side hit onRightWall or onLeftWall.
// Velocity on that axis is zeroed, or reversed and scaled by kBounceKeep for non-player entities.
// The player instead collects non-static entities it touches (score +1) and respawns on touching
// a doesDamage box. Static entities never move but still block others.
template <typename... Components>

class CollisionSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("CollisionSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        for (auto& e : em) {
            auto id = e.GetID();
            if (em.IsValid(id)) {
                if (em.template HasComponent<CollisionComponent>(id) &&
                    em.template HasComponent<LocationComponent>(id)) {
                    auto& collisionComponent = em.template GetComponent<CollisionComponent>(id);
                    auto& locationComponent = em.template GetComponent<LocationComponent>(id);

                    if (collisionComponent.staticEntity) {
                        continue;
                    }

                    Rect currentBox{
                        Point2D(
                            collisionComponent.collisionBox.topLeft.x + locationComponent.loc.x,
                            collisionComponent.collisionBox.topLeft.y + locationComponent.loc.y),
                        collisionComponent.collisionBox.width,
                        collisionComponent.collisionBox.height,
                    };

                    bool wasOnGround = collisionComponent.onGround;

                    collisionComponent.onGround = 0;
                    collisionComponent.onCeiling = 0;
                    collisionComponent.onLeftWall = 0;
                    collisionComponent.onRightWall = 0;

                    for (auto& other : em) {
                        auto otherId = other.GetID();
                        if (otherId == id) {
                            continue;
                        }

                        if (em.IsValid(otherId)) {
                            if (em.template HasComponent<CollisionComponent>(otherId) &&
                                em.template HasComponent<LocationComponent>(otherId)) {
                                auto& otherCollisionComponent =
                                    em.template GetComponent<CollisionComponent>(otherId);
                                auto& otherLocationComponent =
                                    em.template GetComponent<LocationComponent>(otherId);

                                Rect otherBox{
                                    Point2D(otherCollisionComponent.collisionBox.topLeft.x +
                                                otherLocationComponent.loc.x,
                                            otherCollisionComponent.collisionBox.topLeft.y +
                                                otherLocationComponent.loc.y),
                                    otherCollisionComponent.collisionBox.width,
                                    otherCollisionComponent.collisionBox.height,
                                };

                                // Pickup and respawn are checked first, then the side the entity
                                // came from; the first match wins.
                                if (Overlaps(currentBox, otherBox)) {
                                    if (em.template HasComponent<InputComponent>(id) &&
                                        !otherCollisionComponent.staticEntity) {
                                        em.RemoveEntity(otherId);
                                        for (auto& s : em) {
                                            if (em.template HasComponent<ScoreComponent>(
                                                    s.GetID())) {
                                                auto& scoreComponent =
                                                    em.template GetComponent<ScoreComponent>(
                                                        s.GetID());
                                                scoreComponent.score += 1;
                                            }
                                        }
                                        engine->GetSoundManager().GetSound("star").play();
                                        continue;
                                    }

                                    if (em.template HasComponent<InputComponent>(id) &&
                                        otherCollisionComponent.doesDamage &&
                                        em.template HasComponent<RespawnComponent>(id)) {
                                        locationComponent.loc =
                                            em.template GetComponent<RespawnComponent>(id).loc;
                                        auto& movementComponent =
                                            em.template GetComponent<MovementComponent>(id);
                                        movementComponent.velocity = Point2D(0.0f, 0.0f);
                                        break;
                                    }

                                    if (collisionComponent.previousCollisionBox.topLeft.y +
                                            collisionComponent.previousCollisionBox.height <=
                                        otherBox.topLeft.y) {
                                        // Came from above: lands on top of the other box.
                                        collisionComponent.onGround = 1;
                                        locationComponent.loc.y =
                                            otherBox.topLeft.y -
                                            collisionComponent.collisionBox.height -
                                            collisionComponent.collisionBox.topLeft.y;

                                        if (em.template HasComponent<MovementComponent>(id)) {
                                            auto& movementComponent =
                                                em.template GetComponent<MovementComponent>(id);

                                            if (em.template HasComponent<InputComponent>(id)) {
                                                float hitSpeed =
                                                    std::abs(movementComponent.velocity.y);

                                                if (hitSpeed >= kShakeMinSpeed &&
                                                    em.template HasComponent<CameraShake>(id)) {
                                                    auto& shake =
                                                        em.template GetComponent<CameraShake>(id);
                                                    shake.frameLimit = kShakeFrames;
                                                    shake.offset =
                                                        Point2D(0.0f, hitSpeed * kShakeScale);
                                                }
                                                movementComponent.velocity.y = 0;
                                            } else {
                                                movementComponent.velocity.y *=
                                                    -kBounceKeep;
                                            }
                                        }
                                    } else if (collisionComponent.previousCollisionBox.topLeft.y >=
                                               otherBox.topLeft.y + otherBox.height) {
                                        // Came from below: hits the other box's underside.
                                        collisionComponent.onCeiling = 1;
                                        locationComponent.loc.y =
                                            otherBox.topLeft.y + otherBox.height -
                                            collisionComponent.collisionBox.topLeft.y;

                                        if (em.template HasComponent<MovementComponent>(id)) {
                                            auto& movementComponent =
                                                em.template GetComponent<MovementComponent>(id);

                                            if (em.template HasComponent<InputComponent>(id)) {
                                                // abs() because upward speed is negative.
                                                float hitSpeed =
                                                    std::abs(movementComponent.velocity.y);

                                                if (hitSpeed >= kShakeMinSpeed &&
                                                    em.template HasComponent<CameraShake>(id)) {
                                                    auto& shake =
                                                        em.template GetComponent<CameraShake>(id);
                                                    shake.frameLimit = kShakeFrames;
                                                    shake.offset =
                                                        Point2D(0.0f, hitSpeed * kShakeScale);
                                                }
                                                movementComponent.velocity.y = 0;
                                            } else {
                                                movementComponent.velocity.y *=
                                                    -kBounceKeep;
                                            }
                                        }

                                    } else if (collisionComponent.previousCollisionBox.topLeft.x +
                                                   collisionComponent.previousCollisionBox.width <=
                                               otherBox.topLeft.x) {
                                        // Came from the left: a wall is on its right.
                                        collisionComponent.onRightWall = 1;
                                        locationComponent.loc.x =
                                            otherBox.topLeft.x -
                                            collisionComponent.collisionBox.width -
                                            collisionComponent.collisionBox.topLeft.x;

                                        if (em.template HasComponent<MovementComponent>(id)) {
                                            auto& movementComponent =
                                                em.template GetComponent<MovementComponent>(id);
                                            if (em.template HasComponent<InputComponent>(id)) {
                                                float hitSpeed =
                                                    std::abs(movementComponent.velocity.x);

                                                if (hitSpeed >= kShakeMinSpeed &&
                                                    em.template HasComponent<CameraShake>(id)) {
                                                    auto& shake =
                                                        em.template GetComponent<CameraShake>(id);
                                                    shake.frameLimit = kShakeFrames;
                                                    shake.offset =
                                                        Point2D(hitSpeed * kShakeScale, 0.0f);
                                                }
                                                movementComponent.velocity.x = 0;
                                            } else {
                                                movementComponent.velocity.x *=
                                                    -kBounceKeep;
                                            }
                                        }
                                    } else if (collisionComponent.previousCollisionBox.topLeft.x >=
                                               otherBox.topLeft.x + otherBox.width) {
                                        // Came from the right: a wall is on its left.
                                        collisionComponent.onLeftWall = 1;
                                        locationComponent.loc.x =
                                            otherBox.topLeft.x + otherBox.width -
                                            collisionComponent.collisionBox.topLeft.x;
                                        if (em.template HasComponent<MovementComponent>(id)) {
                                            auto& movementComponent =
                                                em.template GetComponent<MovementComponent>(id);
                                            if (em.template HasComponent<InputComponent>(id)) {
                                                float hitSpeed =
                                                    std::abs(movementComponent.velocity.x);

                                                if (hitSpeed >= kShakeMinSpeed &&
                                                    em.template HasComponent<CameraShake>(id)) {
                                                    auto& shake =
                                                        em.template GetComponent<CameraShake>(id);
                                                    shake.frameLimit = kShakeFrames;
                                                    shake.offset =
                                                        Point2D(hitSpeed * kShakeScale, 0.0f);
                                                }
                                                movementComponent.velocity.x = 0;
                                            } else {
                                                movementComponent.velocity.x *=
                                                    -kBounceKeep;
                                            }
                                        }
                                    }
                                    currentBox.topLeft.x =
                                        collisionComponent.collisionBox.topLeft.x +
                                        locationComponent.loc.x;
                                    currentBox.topLeft.y =
                                        collisionComponent.collisionBox.topLeft.y +
                                        locationComponent.loc.y;
                                }
                            }
                        }
                    }

                    if (em.template HasComponent<InputComponent>(id) &&
                        collisionComponent.onGround && !wasOnGround) {
                        engine->GetSoundManager().GetSound("land").play();
                    }
                }
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
