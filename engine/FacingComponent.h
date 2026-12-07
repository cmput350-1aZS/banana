#pragma once

#include <array>

#include "SpriteManager.h"

namespace ECSEngine {

// Which way a character is looking, and its 3 walking pictures for each of the 8 directions.
// facing is a spot in pictures, numbered in the order of the characters sheet:
//   0 down, 1 left, 2 right, 3 up, 4 up-left, 5 up-right, 6 down-left, 7 down-right.
// pictures[facing] holds that direction's 3 sheet columns in order; column 2 (spot 1) is standing.
struct FacingComponent {
    std::array<std::array<SpriteID, 3>, 8> pictures;
    int facing = 0;                   // starts facing down
    int step = 0;                     // where in the walk loop 1, 2, 3, 2 it is: 0 to 3
    float timer = 0.0f;               // seconds spent on the current step
    float secondsPerPicture = 0.15f;  // how long each walk picture stays on screen
};

}  // namespace ECSEngine
