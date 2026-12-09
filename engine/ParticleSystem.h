#pragma once

#include <cmath>
#include <cstdint>
#include <string>

#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementComponent.h"
#include "ParticleComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"

namespace ECSEngine {

// Spawns `count` particles at center, flying outward at evenly spaced angles at `speed` px/s.
// Each lives `seconds` and is a `size` px square on `layer`. Creating entities invalidates the
// entity iterator, so call it after a loop over the entities, not inside it.
template <typename EntityManagerType>
void SpawnBurst(EntityManagerType& em, Point2D center, SpriteID picture, int count, float speed,
                float seconds, float size, std::uint8_t layer) {
    for (int i = 0; i < count; ++i) {
        float angle = 2.0f * 3.14159265f * static_cast<float>(i) / static_cast<float>(count);
        EntityID particle = em.CreateEntity("particle");
        em.AddComponent(particle, LocationComponent{center});
        em.AddComponent(particle,
                        MovementComponent{{speed * std::cos(angle), speed * std::sin(angle)}});
        em.AddComponent(particle, SpriteComponent(picture,
                                                  Rect{{-size / 2.0f, -size / 2.0f}, size, size},
                                                  true, layer));
        em.AddComponent(particle, ParticleComponent{seconds});
    }
}

// Removes each particle when its secondsLeft runs out.
template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        float frameTime = engine->GetFrameTime();
        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<ParticleComponent>(id)) {
                continue;
            }
            auto& particle = em.template GetComponent<ParticleComponent>(id);
            particle.secondsLeft -= frameTime;
            if (particle.secondsLeft <= 0.0f) {
                em.RemoveEntity(id);
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
