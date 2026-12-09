#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "ECSEngine.h"
#include "EmployeeComponent.h"
#include "FacingComponent.h"
#include "LocationComponent.h"
#include "MovementComponent.h"
#include "SpriteComponent.h"
#include "WalkerComponent.h"

// The most employees in the store.
const std::size_t kMaxEmployees = 4;
// Time between one employee coming in and the next, in s.
const float kEmployeeSpawnGap = 75.0f;

// Brings employees in through the staff door under the STAFF ONLY sign: the first at once, then
// one more every kEmployeeSpawnGap until there are kMaxEmployees.
template <typename... Components>
class EmployeeSpawnSystem : public ECSEngine::System<Components...> {
public:
    // look: walking pictures (see main). layer: draw layer. cone: sight cone picture.
    // mark: the red "!" shown while chasing.
    EmployeeSpawnSystem(const ECSEngine::FacingComponent& look, std::uint8_t layer,
                        ECSEngine::SpriteID cone, ECSEngine::SpriteID mark)
        : mLook(look), mLayer(layer), mCone(cone), mMark(mark) {}

    const std::string& GetName() const override {
        static const std::string name("EmployeeSpawnSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        if (mSpawned >= kMaxEmployees) {
            return ECSEngine::kContinue;
        }
        mWait -= engine->GetFrameTime();
        if (mWait > 0) {
            return ECSEngine::kContinue;
        }
        mWait = kEmployeeSpawnGap;
        mSpawned++;

        // Staff door square (2, 25); location is the picture's middle, kFeetBelow above the feet.
        auto& em = scene->GetEntityManager();
        // The cone box is twice kSightRange each way because the wedge starts in its middle.
        // Layer 5 is floor level, under shelves and characters.
        ECSEngine::EntityID cone = em.CreateEntity("sight cone");
        em.AddComponent(cone, ECSEngine::LocationComponent{{192, 1850}});
        ECSEngine::SpriteComponent coneSprite(mCone, ECSEngine::Rect{{-kSightRange, -kSightRange},
                                                              2 * kSightRange, 2 * kSightRange},
                                              true, 5);
        coneSprite.rotation = 270;
        em.AddComponent(cone, coneSprite);

        // The "!" sits 4 px above the hair, which starts 36 px above the picture's middle. Hidden
        // until a chase; onTop so shelves never cover it.
        ECSEngine::EntityID mark = em.CreateEntity("chase mark");
        em.AddComponent(mark, ECSEngine::LocationComponent{{192, 1850}});
        ECSEngine::SpriteComponent markSprite(mMark, ECSEngine::Rect{{-6, -68}, 12, 28}, true,
                                              mLayer);
        markSprite.visible = false;
        markSprite.onTop = true;
        em.AddComponent(mark, markSprite);

        ECSEngine::EntityID employee = em.CreateEntity("employee");
        em.AddComponent(employee, ECSEngine::LocationComponent{{192, 1850}});
        em.AddComponent(employee, ECSEngine::MovementComponent{{0, 0}});
        em.AddComponent(employee, ECSEngine::SpriteComponent(mLook.pictures[3][1],
                                                             ECSEngine::Rect{{-40, -56}, 80, 112},
                                                             true, mLayer));
        ECSEngine::FacingComponent facing = mLook;
        facing.facing = 3;
        em.AddComponent(employee, facing);
        WalkerComponent walker;
        walker.speed = kEmployeeSpeed;
        em.AddComponent(employee, walker);
        EmployeeComponent label;
        label.cone = cone;
        label.mark = mark;
        em.AddComponent(employee, label);
        return ECSEngine::kContinue;
    }

private:
    ECSEngine::FacingComponent mLook;  // copied onto each new employee
    std::uint8_t mLayer;
    ECSEngine::SpriteID mCone;
    ECSEngine::SpriteID mMark;
    float mWait = 0;           // s until the next employee; 0 so the first comes at once
    std::size_t mSpawned = 0;  // employees brought in so far (they never leave)
};
