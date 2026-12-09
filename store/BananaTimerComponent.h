#pragma once

#include "Entity.h"

// How long a grabbed banana takes to be replaced, in s.
const float kBananaRespawnSeconds = 3;

// One pending banana respawn, made on every grab. takenFrom is the spot to skip when refilling.
struct BananaTimerComponent {
    float secondsLeft = kBananaRespawnSeconds;
    ECSEngine::EntityID takenFrom;
};
