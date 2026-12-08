#pragma once

#include <bitset>
#include <cstdint>
#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// the sprite rectangle is relative to the entity location in the world
// this is only defined if an entity also has a LocationComponent.
class SpriteComponent {
public:
    SpriteID textureID;
    Rect bounds;
    bool worldSpace;
    std::uint8_t layer = 128;

    float rotation = 0.0f;

    // 1.0 means the sprite moves with the world; smaller values move more slowly.
    float parallaxFactor = 1.0f;

    // used by SpriteSystem to keep the player behind hanging signs.
    bool isPlayer = false;
    bool isParallaxSign = false;
    bool isCollectibleBanana = false;
};

}  // namespace ECSEngine
