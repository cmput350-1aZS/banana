#pragma once

#include "Entity.h"

// How fast employees wander at the start of the run, in pixels per second. A playtest value.
const float kEmployeeSpeed = 200;
// How much the wander speed rises, steadily, by closing time (200 at 5:00 left, 230 at 2:30,
// 260 at 0:00). Chasing adds kChaseSpeedBoost on top, so 290 at most, still below the player's
// 300. A playtest value.
const float kEmployeeSpeedRise = 60;
// How much faster than its wander speed a chasing employee walks (200 + 30 = 230, below the
// player's 300, so the player can get away). A playtest value.
const float kChaseSpeedBoost = 30;
// How far an employee sees, in pixels (2.5 squares). The drawn sight cone is sized from it too.
// A playtest value.
const float kSightRange = 160;
// How wide an employee's sight cone is, in degrees (half to each side of the way it faces). The
// picture assets/vision-cone.png is drawn for this angle, so redraw it if this changes.
const float kSightConeDegrees = 60;
// How long an employee keeps chasing after it last saw the player, in seconds. A playtest value.
const float kGiveUpSeconds = 3;

// Labels an entity as an employee and holds its chase state, which EmployeeChaseSystem updates.
// Walking is WalkerComponent.
struct EmployeeComponent {
    bool chasing = false;  // true while chasing the player
    float lostFor = 0;     // seconds since it last saw the player, while chasing
    // The entity that draws this employee's sight cone on the floor. EmployeeSpawnSystem makes
    // it with the employee; VisionConeSystem keeps it on the employee and turned its way.
    ECSEngine::EntityID cone = 0;
};
