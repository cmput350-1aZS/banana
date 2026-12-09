#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "BananaBagComponent.h"
#include "ECSEngine.h"
#include "RunComponent.h"
#include "SpriteComponent.h"

// Shows how many bananas the player holds: slot i shows a full banana when i < held, and a ghost
// banana otherwise. Lives work the same way: heart i is full when i < lives, empty otherwise.
// The slots and hearts are the screen-space entities made in main.cpp. Also shows the player's
// score (3 digits) and the time until closing (M:SS) by swapping digit pictures.
template <typename... Components>
class HudSystem : public ECSEngine::System<Components...> {
public:
    // digitPictures holds 11 pictures: 0-9, then ':' at index 10.
    HudSystem(std::vector<ECSEngine::EntityID> slots, ECSEngine::SpriteID banana,
              ECSEngine::SpriteID ghost, std::vector<ECSEngine::EntityID> scoreDigits,
              std::vector<ECSEngine::EntityID> timeDigits,
              std::vector<ECSEngine::SpriteID> digitPictures,
              std::vector<ECSEngine::EntityID> hearts, ECSEngine::SpriteID heart,
              ECSEngine::SpriteID emptyHeart)
        : mSlots(slots),
          mBanana(banana),
          mGhost(ghost),
          mScoreDigits(scoreDigits),
          mTimeDigits(timeDigits),
          mDigitPictures(digitPictures),
          mHearts(hearts),
          mHeart(heart),
          mEmptyHeart(emptyHeart) {}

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

            if (!em.template HasComponent<RunComponent>(id)) {
                continue;
            }
            const auto& run = em.template GetComponent<RunComponent>(id);
            for (std::size_t i = 0; i < mHearts.size(); i++) {
                em.template GetComponent<ECSEngine::SpriteComponent>(mHearts[i]).textureID =
                    static_cast<int>(i) < run.lives ? mHeart : mEmptyHeart;
            }
            // 3 cells only, so the score shows as 000 to 999.
            int score = std::clamp(run.score, 0, 999);
            SetDigit(em, mScoreDigits[0], score / 100);
            SetDigit(em, mScoreDigits[1], score / 10 % 10);
            SetDigit(em, mScoreDigits[2], score % 10);
            // Round up, so the first frame shows 5:00 and 0:00 appears only when time is up.
            int seconds = static_cast<int>(std::ceil(run.timeLeft));
            SetDigit(em, mTimeDigits[0], seconds / 60);
            SetDigit(em, mTimeDigits[1], 10);  // the ':' cell
            SetDigit(em, mTimeDigits[2], seconds % 60 / 10);
            SetDigit(em, mTimeDigits[3], seconds % 10);
        }
        return ECSEngine::kContinue;
    }

private:
    // Shows picture number `cell` (0-9 a digit, 10 the ':') on one digit entity.
    template <typename EM>
    void SetDigit(EM& em, ECSEngine::EntityID digit, int cell) {
        em.template GetComponent<ECSEngine::SpriteComponent>(digit).textureID =
            mDigitPictures[static_cast<std::size_t>(cell)];
    }

    std::vector<ECSEngine::EntityID> mSlots;
    ECSEngine::SpriteID mBanana;
    ECSEngine::SpriteID mGhost;
    std::vector<ECSEngine::EntityID> mScoreDigits;
    std::vector<ECSEngine::EntityID> mTimeDigits;
    std::vector<ECSEngine::SpriteID> mDigitPictures;
    std::vector<ECSEngine::EntityID> mHearts;
    ECSEngine::SpriteID mHeart;
    ECSEngine::SpriteID mEmptyHeart;
};
