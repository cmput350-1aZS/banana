#pragma once

#include <string>

#include "Scene.h"
#include "SpriteComponent.h"
#include "StunComponent.h"

// Takes the red "hit" blink off anyone whose stun has ended. BananaProjectileSystem puts it on.
template <typename... Components>
class HitBlinkSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("HitBlinkSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* /*engine*/,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<ECSEngine::SpriteComponent>(id) ||
                em.template HasComponent<ECSEngine::StunComponent>(id)) {
                continue;
            }
            auto& sprite = em.template GetComponent<ECSEngine::SpriteComponent>(id);
            if (sprite.shaderName == "hit") {
                sprite.shaderName = "";
            }
        }
        return ECSEngine::kContinue;
    }
};
