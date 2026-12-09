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

// Creates `count` particles at center, flying outward at evenly spaced angles (360 / count
// degrees apart) at `speed` px/s, each living `seconds`. Each one is size x size pixels, centred
// on its location, drawn on `layer`. Creating entities grows the entity list, so never call this
// inside a loop over the entities: collect the centres in the loop and call it afterwards.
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

// Counts every particle's time down by the frame time and removes the particle at 0.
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
