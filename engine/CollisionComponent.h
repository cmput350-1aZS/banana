#pragma once

#include <bitset>
#include <unordered_map>
#include <cstdint>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

/**
 * @brief Collision data for one entity: its boxes and which sides touched something.
 *
 * CollisionLateSystem fills previousCollisionBox; CollisionSystem reads the boxes and sets the
 * contact flags.
 */
struct CollisionComponent {
    uint8_t staticEntity : 1 = 0;  // Never pushed by CollisionSystem, but still blocks others.
    uint8_t doesDamage : 1 = 0;    // Touching it sends the player to its respawn location.
    // Contact flags from the last CollisionSystem run: pushed out of another box on that side.
    uint8_t onGround : 1 = 0;
    uint8_t onCeiling : 1 = 0;
    uint8_t onLeftWall : 1 = 0;
    uint8_t onRightWall : 1 = 0;
    // Box as an offset from the entity's location.
    Rect collisionBox{};
    // Last frame's box in world position (offset + location).
    Rect previousCollisionBox{};
};

}  // namespace ECSEngine
