#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "BananaBagComponent.h"
#include "ECSEngine.h"
#include "SpriteComponent.h"

// Shows how many bananas the player holds: slot i shows a full banana when i < held, and a ghost
// banana otherwise. The slots are the screen-space entities made in main.cpp.
template <typename... Components>
class HudSystem : public ECSEngine::System<Components...> {
public:
    HudSystem(std::vector<ECSEngine::EntityID> slots, ECSEngine::SpriteID banana,
              ECSEngine::SpriteID ghost)
        : mSlots(slots), mBanana(banana), mGhost(ghost) {}

    const std::string& GetName() const override {
        static const std::string name("HudSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>*,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<BananaBagComponent>(id)) {
                continue;
            }
            int held = em.template GetComponent<BananaBagComponent>(id).held;
            for (std::size_t i = 0; i < mSlots.size(); i++) {
                em.template GetComponent<ECSEngine::SpriteComponent>(mSlots[i]).textureID =
                    static_cast<int>(i) < held ? mBanana : mGhost;
            }
        }
        return ECSEngine::kContinue;
    }

private:
    std::vector<ECSEngine::EntityID> mSlots;
    ECSEngine::SpriteID mBanana;
    ECSEngine::SpriteID mGhost;
};
