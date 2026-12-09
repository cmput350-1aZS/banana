#pragma once

namespace ECSEngine {

// Marks an entity as stunned: it does not walk while it has this. StunSystem removes it when
// secondsLeft (s) reaches 0.
struct StunComponent {
    float secondsLeft;
};

}  // namespace ECSEngine
