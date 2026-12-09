#pragma once

#include <array>

#include "SpriteManager.h"

namespace ECSEngine {

// Walk animation for a character. facing indexes pictures in character-sheet order: 0 down,
// 1 left, 2 right, 3 up, 4 up-left, 5 up-right, 6 down-left, 7 down-right. Each direction has
// 3 frames; frame 1 is the standing pose.
struct FacingComponent {
    std::array<std::array<SpriteID, 3>, 8> pictures;
    int facing = 0;
    int step = 0;                     // Position in the walk loop (frames 0, 1, 2, 1): 0 to 3.
    float timer = 0.0f;               // Time on the current step, in s.
    float secondsPerPicture = 0.15f;  // Time each walk frame is shown, in s.
};

}  // namespace ECSEngine
