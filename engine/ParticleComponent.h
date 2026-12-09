#pragma once

namespace ECSEngine {

// Marks an entity as a particle: a short-lived picture that ParticleSystem removes when
// secondsLeft reaches 0. It moves like anything else, with a MovementComponent.
struct ParticleComponent {
    float secondsLeft;
};

}  // namespace ECSEngine
