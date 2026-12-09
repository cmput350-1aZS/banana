
#pragma once

#include "MathUtil.h"

namespace ECSEngine {

// The camera's state: where it is, its zoom (worldUnitsPerPixel) and the size of the world.
struct CameraComponent {
    Point2D position;  // camera center in world coordinates

    float worldUnitsPerPixel;

    float worldWidth;  // total width of the store
    float worldHeight; // total height of the store

    Rect hardExclusion;
    Rect softExclusion;

    float speed;
};

} // namespace ECSEngine
