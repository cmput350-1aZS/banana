#pragma once

#include "BananaProjectileComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"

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
                !em.template HasComponent<ECSEngine::BananaProjectileComponent>(id)) {
                continue;
            }

            auto& projectile =
                em.template GetComponent<ECSEngine::BananaProjectileComponent>(id);

            projectile.lifetime -= dt;

            if (projectile.lifetime <= 0.0f) {
                em.RemoveEntity(id);
                continue;
            }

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