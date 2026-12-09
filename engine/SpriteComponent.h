#pragma once

#include <bitset>
#include <cstdint>
#include <string>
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
    // The lab machines' g++ 9 can't fill a plain struct with round brackets, so these
    // constructors allow both SpriteComponent(id, box, true, layer) and SpriteComponent x;.
    SpriteComponent() = default;
    SpriteComponent(SpriteID id, Rect box, bool inWorld, std::uint8_t spriteLayer)
        : textureID(id), bounds(box), worldSpace(inWorld), layer(spriteLayer) {}

    SpriteID textureID;
    Rect bounds;
    bool worldSpace;
    std::uint8_t layer = 128;
    std::string shaderName = "";

    float rotation = 0.0f;

    // 1.0 means the sprite moves with the world; smaller values move more slowly.
    float parallaxFactor = 1.0f;
    // true applies parallax sideways only, so scenery behind windows stays inside the frames.
    bool parallaxXOnly = false;

    // used by SpriteSystem to keep the player behind hanging signs.
    bool isPlayer = false;
    bool isParallaxSign = false;
    bool isCollectibleBanana = false;
    // false skips drawing; the entity keeps running as usual.
    bool visible = true;
    // Drawn after every depth-sorted world sprite, so nothing in the store can cover it.
    bool onTop = false;
};

}  // namespace ECSEngine
