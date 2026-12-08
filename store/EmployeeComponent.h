#pragma once

// How fast employees wander, in pixels per second. It will rise to 260 by closing time once the
// closing-time clock exists. A playtest value.
const float kEmployeeSpeed = 200;

// Labels an entity as an employee. It holds no data yet; seeing and chasing the player will use
// it. Walking is WalkerComponent.
struct EmployeeComponent {};
