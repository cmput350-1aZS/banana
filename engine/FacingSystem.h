#pragma once

#include <array>

#include "FacingComponent.h"
#include "MovementComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"

namespace ECSEngine {

// Picks each character's sprite frame from its facing and walk loop. Runs after the system that
// sets facing (the store's TopDownInputSystem) and before SpriteSystem draws.
template <typename... Components>
class FacingSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("FacingSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        // Frame shown at each step of the walk loop.
        static constexpr std::array<std::size_t, 4> kStepPicture = {0, 1, 2, 1};

        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<FacingComponent>(id) ||
                !em.template HasComponent<SpriteComponent>(id)) {
                continue;
            }

            auto& facing = em.template GetComponent<FacingComponent>(id);
            auto& sprite = em.template GetComponent<SpriteComponent>(id);

            bool walking = false;
            if (em.template HasComponent<MovementComponent>(id)) {
                const auto& velocity = em.template GetComponent<MovementComponent>(id).velocity;
                walking = velocity.x != 0 || velocity.y != 0;
            }

            std::size_t picture = 1;  // Standing pose.
            if (walking) {
                facing.timer += engine->GetFrameTime();
                if (facing.timer >= facing.secondsPerPicture) {
                    facing.timer -= facing.secondsPerPicture;
                    facing.step = (facing.step + 1) % 4;
                }
                picture = kStepPicture[static_cast<std::size_t>(facing.step)];
            } else {
                facing.step = 0;
                facing.timer = 0.0f;
            }

            sprite.textureID = facing.pictures[static_cast<std::size_t>(facing.facing)][picture];
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
