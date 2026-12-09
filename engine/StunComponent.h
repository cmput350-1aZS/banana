#pragma once

namespace ECSEngine {

// Marks an entity as stunned: while it has this component it does not walk. Having the component
// means stunned, so there is no flag to reset; StunSystem counts it down and removes it at 0.
struct StunComponent {
    float secondsLeft;
};

}  // namespace ECSEngine
