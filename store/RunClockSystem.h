#pragma once

#include <string>

#include "ECSEngine.h"
#include "RunComponent.h"

// The closing-time countdown: takes each frame's time off the player's RunComponent::timeLeft and
// stops at 0. It only runs while the game scene is on top, so the pause screen freezes it.
template <typename... Components>
class RunClockSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("RunClockSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        float frameTime = engine->GetFrameTime();
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<RunComponent>(id)) {
                continue;
            }
            auto& run = em.template GetComponent<RunComponent>(id);
            run.timeLeft -= frameTime;
            if (run.timeLeft < 0.0f) {
                run.timeLeft = 0.0f;
            }
        }
        return ECSEngine::kContinue;
    }
};
