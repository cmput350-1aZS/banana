#pragma once

#include <string>

#include "AngryComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"

// Counts every AngryComponent down by the frame time. When the time is up it removes the component
// and takes the red shader off the sprite, so the shopper looks normal again.
template <typename... Components>
class AngrySystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("AngrySystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        float frameTime = engine->GetFrameTime();
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<AngryComponent>(id)) {
                continue;
            }
            auto& angry = em.template GetComponent<AngryComponent>(id);
            angry.secondsLeft -= frameTime;
            if (angry.secondsLeft <= 0.0f) {
                em.template RemoveComponent<AngryComponent>(id);
                if (em.template HasComponent<ECSEngine::SpriteComponent>(id)) {
                    em.template GetComponent<ECSEngine::SpriteComponent>(id).shaderName = "";
                }
            }
        }
        return ECSEngine::kContinue;
    }
};
