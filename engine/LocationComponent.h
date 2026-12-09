#pragma once

#include <bitset>
#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// Top-left position of an entity, in px. Sprite and collision boxes are offsets from it, so
// moving it moves them too.
struct LocationComponent {
    Point2D loc;
};


}  // namespace ECSEngine
