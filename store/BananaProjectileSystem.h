#pragma once

#include <algorithm>

#include "BananaProjectileComponent.h"
#include "CollisionComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "LocationComponent.h"

template <typename... Components>
class BananaProjectileSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("BananaProjectileSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        ECSEngine::EngineView<Components...>* engine,
        ECSEngine::SceneView<Components...>* scene) override {

        auto& em = scene->GetEntityManager();

        float dt = engine->GetFrameTime();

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

        return ECSEngine::kContinue;
    }
};