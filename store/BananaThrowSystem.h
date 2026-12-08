#pragma once

#include <array>
#include <vector>

#include "BananaBagComponent.h"
#include "BananaProjectileComponent.h"
#include "FacingComponent.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"

template <typename... Components>
class BananaThrowSystem : public ECSEngine::System<Components...> {
public:
    explicit BananaThrowSystem(ECSEngine::SpriteID picture)
        : bananaPicture(picture) {}

    const std::string& GetName() const override {
        static const std::string name("BananaThrowSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        ECSEngine::EngineView<Components...>*,
        ECSEngine::SceneView<Components...>* scene) override {

        auto& em = scene->GetEntityManager();

        static const std::array<ECSEngine::Point2D, 8> directions = {{
            {0.0f, 1.0f},
            {-1.0f, 0.0f},
            {1.0f, 0.0f},
            {0.0f, -1.0f},
            {-0.7071f, -0.7071f},
            {0.7071f, -0.7071f},
            {-0.7071f, 0.7071f},
            {0.7071f, 0.7071f}
        }};

        struct ThrowRequest {
            float x;
            float y;
            float velocityX;
            float velocityY;
        };

        std::vector<ThrowRequest> requests;

        constexpr float throwSpeed = 500.0f;

        // first collect throw requests
        for (auto& e : em) {
            auto id = e.GetID();

            if (!em.IsValid(id) ||
                !em.template HasComponent<BananaBagComponent>(id) ||
                !em.template HasComponent<ECSEngine::InputComponent>(id) ||
                !em.template HasComponent<ECSEngine::FacingComponent>(id) ||
                !em.template HasComponent<ECSEngine::LocationComponent>(id)) {
                continue;
            }

            auto& bag = em.template GetComponent<BananaBagComponent>(id);
            auto& input = em.template GetComponent<ECSEngine::InputComponent>(id);

            bool spaceDown = input.keydown[ECSEngine::Key::Space];
            bool justPressed = spaceDown && !bag.spaceWasDown;

            bag.spaceWasDown = spaceDown;

            if (!justPressed || bag.held <= 0) {
                continue;
            }

            const auto& facing =
                em.template GetComponent<ECSEngine::FacingComponent>(id);

            if (facing.facing < 0 || facing.facing >= 8) {
                continue;
            }

            const auto& location =
                em.template GetComponent<ECSEngine::LocationComponent>(id);

            auto direction = directions[facing.facing];

            // spawn the banana in front of the monkey
            float centerX = location.loc.x + 40.0f;
            float centerY = location.loc.y + 56.0f;

            float bananaX = centerX + direction.x * 32.0f - 24.0f;
            float bananaY = centerY + direction.y * 32.0f - 24.0f;

            requests.push_back({
                bananaX,
                bananaY,
                direction.x * throwSpeed,
                direction.y * throwSpeed
            });

            bag.held--;
        }

        // create projectiles after entity iteration is finished
        for (const auto& request : requests) {
            auto banana = em.CreateEntity("thrown banana");

            em.AddComponent(
                banana,
                ECSEngine::LocationComponent{{request.x, request.y}}
            );

            em.AddComponent(
                banana,
                ECSEngine::MovementComponent{{
                    request.velocityX,
                    request.velocityY
                }}
            );

            ECSEngine::SpriteComponent bananaSprite(
                bananaPicture,
                ECSEngine::Rect{{0, 0}, 48, 48},
                true,
                21
            );

            bananaSprite.isCollectibleBanana = false;
            bananaSprite.isParallaxSign = false;

            em.AddComponent(banana, bananaSprite);

            ECSEngine::BananaProjectileComponent projectile;
            projectile.startPosition = {request.x, request.y};
            projectile.previousPosition = {request.x, request.y};
            projectile.maxTravelDistance = 300.0f;

            em.AddComponent(banana, projectile);
        }

        return ECSEngine::kContinue;
    }

private:
    ECSEngine::SpriteID bananaPicture;
};