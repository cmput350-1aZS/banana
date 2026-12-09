#pragma once

#include "Entity.h"

// Wander speed at the start of the run, in px/s.
const float kEmployeeSpeed = 200;
// How much the wander speed rises by closing time, in px/s.
const float kEmployeeSpeedRise = 60;
// Extra speed while chasing, in px/s. Chasers outrun the walking player, so escaping needs the
// dash or a corner.
const float kChaseSpeedBoost = 100;
// How far an employee sees, in px. The drawn sight cone is sized from it too.
const float kSightRange = 160;
// Full width of the sight cone, in degrees. assets/vision-cone.png is drawn for this angle.
const float kSightConeDegrees = 60;
// How long an employee keeps chasing after it last saw the player, in s.
const float kGiveUpSeconds = 3;

// Marks an entity as an employee and holds its chase state, which EmployeeChaseSystem updates.
struct EmployeeComponent {
    bool chasing = false;
    float lostFor = 0;  // s since it last saw the player
    // Sight cone entity, made by EmployeeSpawnSystem and moved by VisionConeSystem.
    ECSEngine::EntityID cone = 0;
    // Red "!" above the head, made by EmployeeSpawnSystem; VisionConeSystem shows it while chasing.
    ECSEngine::EntityID mark = 0;
};
