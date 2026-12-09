#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>

#include "ECSEngine.h"
#include "FacingComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "ShopperComponent.h"
#include "SpriteComponent.h"
#include "WalkerComponent.h"

// The most shoppers in the store at once.
const std::size_t kMaxShoppers = 10;
// Shopper walking speed, in px/s.
const float kShopperSpeed = 180;
// Bounds of the random wait before the next shopper comes in, in s.
const float kSpawnWaitMin = 1.0f;
const float kSpawnWaitMax = 5.0f;

// Brings shoppers in through the front door; the store starts empty. When the wait runs out it
// picks a new random wait and, if there are fewer than kMaxShoppers, makes one with a random look.
template <typename... Components>
class ShopperSpawnSystem : public ECSEngine::System<Components...> {
public:
    // looks: the shoppers' walking pictures (see main). layer: the draw layer.
    ShopperSpawnSystem(std::array<ECSEngine::FacingComponent, 3> looks, std::uint8_t layer)
        : mLooks(looks), mLayer(layer), mRandom(std::random_device{}()) {
        mWait = NextWait();
    }

    const std::string& GetName() const override {
        static const std::string name("ShopperSpawnSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        mWait -= engine->GetFrameTime();
        if (mWait > 0) {
            return ECSEngine::kContinue;
        }
        mWait = NextWait();

        auto& em = scene->GetEntityManager();
        std::size_t shoppers = 0;
        for (auto& e : em) {
            if (em.IsValid(e.GetID()) && em.template HasComponent<ShopperComponent>(e.GetID())) {
                shoppers++;
            }
        }
        if (shoppers >= kMaxShoppers) {
            return ECSEngine::kContinue;
        }

        // Front door square (15, 0); location is the picture's middle, kFeetBelow above the feet.
        std::uniform_int_distribution<std::size_t> pickLook(0, mLooks.size() - 1);
        const ECSEngine::FacingComponent& look = mLooks[pickLook(mRandom)];
        ECSEngine::EntityID shopper = em.CreateEntity("shopper");
        em.AddComponent(shopper, ECSEngine::LocationComponent{{1024, 250}});
        em.AddComponent(shopper, ECSEngine::MovementComponent{{0, 0}});
        // Starts on the look's standing picture facing down; FacingSystem takes over from there.
        em.AddComponent(shopper, ECSEngine::SpriteComponent(look.pictures[0][1],
                                                            ECSEngine::Rect{{-40, -56}, 80, 112},
                                                            true, mLayer));
        em.AddComponent(shopper, look);
        WalkerComponent walker;
        walker.speed = kShopperSpeed;
        em.AddComponent(shopper, walker);
        em.AddComponent(shopper, ShopperComponent{});
        return ECSEngine::kContinue;
    }

private:
    float NextWait() {
        std::uniform_real_distribution<float> pick(kSpawnWaitMin, kSpawnWaitMax);
        return pick(mRandom);
    }

    std::array<ECSEngine::FacingComponent, 3> mLooks;  // copied onto each new shopper
    std::uint8_t mLayer;
    std::mt19937 mRandom;
    float mWait;  // s until the next shopper may come in
};
