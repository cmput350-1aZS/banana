#pragma once

#include "MathUtil.h"

namespace ECSEngine {

struct BananaProjectileComponent {
    float rotationSpeed = 720.0f;
    float lifetime = 2.0f;
    Point2D startPosition;
    Point2D previousPosition;
    float maxTravelDistance = 300.0f;
};

}