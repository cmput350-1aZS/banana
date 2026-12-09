#pragma once

namespace ECSEngine {

// Marks a short-lived particle; ParticleSystem removes it when secondsLeft (s) reaches 0.
struct ParticleComponent {
    float secondsLeft;
};

}  // namespace ECSEngine
