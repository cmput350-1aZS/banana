#pragma once

#include "Entity.h"

// Seconds between a grab and the new banana it brings. A starting value to tune in playtesting.
const float kBananaRespawnSeconds = 3;

// One wait for a new banana. GrabSystem makes a timer entity with this component on every grab;
// the respawn system counts it down, then puts a banana on a random empty spot other than
// takenFrom and deletes the timer.
struct BananaTimerComponent {
    float secondsLeft = kBananaRespawnSeconds;
    ECSEngine::EntityID takenFrom;  // the spot the grabbed banana came from
};
