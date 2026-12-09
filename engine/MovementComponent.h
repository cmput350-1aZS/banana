#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// Velocity that MovementSystem applies to LocationComponent each frame.
struct MovementComponent {
    Point2D velocity;  // In px/s.
};

}  // namespace ECSEngine
