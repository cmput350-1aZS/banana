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

// The most employees in the store. A playtest value.
const std::size_t kMaxEmployees = 4;
// Seconds between one employee coming in and the next: at 0:00, 1:15, 2:30 and 3:45. A playtest
// value.
const float kEmployeeSpawnGap = 75.0f;

// Brings employees in through the staff door under the STAFF ONLY sign. The first comes in at
// once, then one more every kEmployeeSpawnGap seconds until there are kMaxEmployees. WalkSystem
// then walks them.
template <typename... Components>
class EmployeeSpawnSystem : public ECSEngine::System<Components...> {
public:
    // look: the employee look's walking pictures (see main). layer: the draw layer for employees.
    // cone: the sight cone picture (assets/vision-cone.png).
    EmployeeSpawnSystem(const ECSEngine::FacingComponent& look, std::uint8_t layer,
                        ECSEngine::SpriteID cone)
        : mLook(look), mLayer(layer), mCone(cone) {}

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

        // Feet in the middle of staff door square (2, 25): x = 32 + 2 * 64 + 32 = 192,
        // y = 256 + 25 * 64 + 32 = 1888. The location is the middle of the picture, kFeetBelow
        // (38 px) above the feet, so y = 1850.
        auto& em = scene->GetEntityManager();
        // Its sight cone: the cone picture centred on the employee, stretched so the wedge is
        // kSightRange long (the box is twice that each way, because the wedge starts in the
        // middle). Layer 5 is floor level, under shelves and characters. Turned 270 degrees to
        // point up like the employee.
        ECSEngine::EntityID cone = em.CreateEntity("sight cone");
        em.AddComponent(cone, ECSEngine::LocationComponent{{192, 1850}});
        ECSEngine::SpriteComponent coneSprite(mCone, ECSEngine::Rect{{-kSightRange, -kSightRange},
                                                              2 * kSightRange, 2 * kSightRange},
                                              true, 5);
        coneSprite.rotation = 270;
        em.AddComponent(cone, coneSprite);

        ECSEngine::EntityID employee = em.CreateEntity("employee");
        em.AddComponent(employee, ECSEngine::LocationComponent{{192, 1850}});
        em.AddComponent(employee, ECSEngine::MovementComponent{{0, 0}});
        // Starts standing, facing up (spot 3), as if just in through the door.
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
        em.AddComponent(employee, label);
        return ECSEngine::kContinue;
    }

private:
    ECSEngine::FacingComponent mLook;  // copied onto each new employee
    std::uint8_t mLayer;
    ECSEngine::SpriteID mCone;
    float mWait = 0;           // seconds until the next employee; 0 so the first comes at once
    std::size_t mSpawned = 0;  // employees brought in so far (they never leave)
};
