#pragma once

#include <algorithm>
#include <vector>

#include "AngryComponent.h"
#include "BananaProjectileComponent.h"
#include "CollisionComponent.h"
#include "ParticleSystem.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "LocationComponent.h"
#include "RunComponent.h"
#include "EmployeeComponent.h"
#include "ShopperComponent.h"
#include "StunComponent.h"

template <typename... Components>
class BananaProjectileSystem : public ECSEngine::System<Components...> {
public:
    // starPicture is the star that bursts out of a shopper the banana hits.
    explicit BananaProjectileSystem(ECSEngine::SpriteID starPicture) : mStarPicture(starPicture) {}

    const std::string& GetName() const override {
        static const std::string name("BananaProjectileSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        ECSEngine::EngineView<Components...>* engine,
        ECSEngine::SceneView<Components...>* scene) override {

        auto& em = scene->GetEntityManager();

        float dt = engine->GetFrameTime();

        // Where to burst stars this frame. Making the stars adds entities, which would break the
        // loop below, so they are only collected here and made after the loop.
        std::vector<ECSEngine::Point2D> starBursts;

        for (auto& e : em) {
            auto id = e.GetID();

            if (!em.IsValid(id) ||
                !em.template HasComponent<ECSEngine::BananaProjectileComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id)) {
                continue;
            }

            auto& projectile =
                em.template GetComponent<ECSEngine::BananaProjectileComponent>(id);

            auto& location =
                em.template GetComponent<ECSEngine::LocationComponent>(id);

            // check maximum travel distance
            float dx = location.loc.x - projectile.startPosition.x;
            float dy = location.loc.y - projectile.startPosition.y;

            float distanceSquared = dx * dx + dy * dy;
            float maxDistanceSquared =
                projectile.maxTravelDistance * projectile.maxTravelDistance;

            if (distanceSquared >= maxDistanceSquared) {
                em.RemoveEntity(id);
                continue;
            }

            // check lifetime
            projectile.lifetime -= dt;

            if (projectile.lifetime <= 0.0f) {
                em.RemoveEntity(id);
                continue;
            }

            // check collision along the banana's movement path
            bool hitBarrier = false;

            constexpr float bananaWidth = 48.0f;
            constexpr float bananaHeight = 48.0f;

            float startX = projectile.previousPosition.x;
            float startY = projectile.previousPosition.y;

            float endX = location.loc.x;
            float endY = location.loc.y;

            for (auto& other : em) {
                auto otherId = other.GetID();

                if (otherId == id ||
                    !em.IsValid(otherId) ||
                    !em.template HasComponent<ECSEngine::CollisionComponent>(otherId) ||
                    !em.template HasComponent<ECSEngine::LocationComponent>(otherId)) {
                    continue;
                }

                const auto& collision =
                    em.template GetComponent<ECSEngine::CollisionComponent>(otherId);

                // only check static obstacles
                if (!collision.staticEntity) {
                    continue;
                }

                const auto& obstacleLocation =
                    em.template GetComponent<ECSEngine::LocationComponent>(otherId);

                const auto& box = collision.collisionBox;

                // expand the obstacle by the banana's size
                // this lets us test the banana using its top-left position
                float left =
                    obstacleLocation.loc.x + box.topLeft.x - bananaWidth;
                float right =
                    obstacleLocation.loc.x + box.topLeft.x + box.width;

                float top =
                    obstacleLocation.loc.y + box.topLeft.y - bananaHeight;
                float bottom =
                    obstacleLocation.loc.y + box.topLeft.y + box.height;

                float tMin = 0.0f;
                float tMax = 1.0f;

                float moveX = endX - startX;
                float moveY = endY - startY;

                // check horizontal movement
                if (moveX == 0.0f) {
                    if (startX < left || startX > right) {
                        continue;
                    }
                } else {
                    float t1 = (left - startX) / moveX;
                    float t2 = (right - startX) / moveX;

                    if (t1 > t2) {
                        std::swap(t1, t2);
                    }

                    tMin = std::max(tMin, t1);
                    tMax = std::min(tMax, t2);
                }

                // check vertical movement
                if (moveY == 0.0f) {
                    if (startY < top || startY > bottom) {
                        continue;
                    }
                } else {
                    float t1 = (top - startY) / moveY;
                    float t2 = (bottom - startY) / moveY;

                    if (t1 > t2) {
                        std::swap(t1, t2);
                    }

                    tMin = std::max(tMin, t1);
                    tMax = std::min(tMax, t2);
                }

                if (tMin <= tMax && tMax >= 0.0f && tMin <= 1.0f) {
                    hitBarrier = true;
                    break;
                }
            }

            if (hitBarrier) {
                em.RemoveEntity(id);
                continue;
            }

            // Shoppers and employees have no collision box, so test the banana's square against
            // each one's picture rectangle. The banana moves about 8 px a frame and a person is
            // 80 px wide, so testing only where the banana is now cannot skip past one. A hit stuns
            // them; someone already stunned is skipped, so the banana flies past them. A shopper
            // hit is worth 2 points and turns them angry; an employee hit is worth 3 (riskier).
            constexpr float kHitStunSeconds = 2.0f;
            constexpr float kShopperAngrySeconds = 5.0f;
            int points = 0;  // what this banana's hit is worth; 0 means no hit yet

            for (auto& other : em) {
                auto otherId = other.GetID();

                bool shopper = em.template HasComponent<ShopperComponent>(otherId);
                bool employee = em.template HasComponent<EmployeeComponent>(otherId);
                if (!em.IsValid(otherId) || (!shopper && !employee) ||
                    em.template HasComponent<ECSEngine::StunComponent>(otherId) ||
                    !em.template HasComponent<ECSEngine::SpriteComponent>(otherId) ||
                    !em.template HasComponent<ECSEngine::LocationComponent>(otherId)) {
                    continue;
                }

                const auto& personLocation =
                    em.template GetComponent<ECSEngine::LocationComponent>(otherId);
                const auto& picture =
                    em.template GetComponent<ECSEngine::SpriteComponent>(otherId).bounds;

                float left = personLocation.loc.x + picture.topLeft.x;
                float top = personLocation.loc.y + picture.topLeft.y;

                if (endX < left + picture.width && endX + bananaWidth > left &&
                    endY < top + picture.height && endY + bananaHeight > top) {
                    // Stars come out of the head: 40 px above the middle of the picture.
                    starBursts.push_back({personLocation.loc.x, personLocation.loc.y - 40.0f});
                    em.AddComponent(otherId, ECSEngine::StunComponent{kHitStunSeconds});
                    if (employee) {
                        points = 3;
                        break;
                    }
                    // Angry: red for 5 s. Hit again while angry, the 5 s start over (adding a
                    // second AngryComponent would lose the first one's storage slot).
                    em.template GetComponent<ECSEngine::SpriteComponent>(otherId).shaderName =
                        "angry";
                    if (em.template HasComponent<AngryComponent>(otherId)) {
                        em.template GetComponent<AngryComponent>(otherId).secondsLeft =
                            kShopperAngrySeconds;
                    } else {
                        em.AddComponent(otherId, AngryComponent{kShopperAngrySeconds});
                    }
                    points = 2;
                    break;
                }
            }

            if (points > 0) {
                // The hit's points go to the player's (the RunComponent's) score.
                for (auto& other : em) {
                    auto otherId = other.GetID();
                    if (em.IsValid(otherId) && em.template HasComponent<RunComponent>(otherId)) {
                        em.template GetComponent<RunComponent>(otherId).score += points;
                    }
                }
                em.RemoveEntity(id);
                continue;
            }

            // remember the current position for the next frame
            projectile.previousPosition = location.loc;

            // rotate banana
            if (em.template HasComponent<ECSEngine::SpriteComponent>(id)) {
                auto& sprite =
                    em.template GetComponent<ECSEngine::SpriteComponent>(id);

                sprite.rotation += projectile.rotationSpeed * dt;

                if (sprite.rotation >= 360.0f) {
                    sprite.rotation -= 360.0f;
                }
            }
        }

        // 6 stars of 16 x 16, 120 px/s for 0.4 s (about 48 px), on layer 200 above everything.
        for (const auto& centre : starBursts) {
            ECSEngine::SpawnBurst(em, centre, mStarPicture, 6, 120.0f, 0.4f, 16.0f, 200);
        }

        return ECSEngine::kContinue;
    }

private:
    ECSEngine::SpriteID mStarPicture;
};