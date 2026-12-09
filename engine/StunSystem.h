#pragma once

#include <string>

#include "Scene.h"
#include "StunComponent.h"

namespace ECSEngine {

// Counts each StunComponent down by the frame time and removes it at 0, which ends the stun.
template <typename... Components>
class StunSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("StunSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        float frameTime = engine->GetFrameTime();
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<StunComponent>(id)) {
                continue;
            }
            auto& stun = em.template GetComponent<StunComponent>(id);
            stun.secondsLeft -= frameTime;
            if (stun.secondsLeft <= 0.0f) {
                em.template RemoveComponent<StunComponent>(id);
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
