#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;
// Packs sprite pictures into one shared atlas texture and hands them out by SpriteID.
class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;
    // Copies sourceRect of the PNG at texturePath into the atlas and returns the ID of a sprite
    // showing it. Throws if the file can't be loaded or the atlas is full.
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
    // Throws std::out_of_range if id was never returned by RegisterTexture.
    sf::Sprite& GetSprite(SpriteID id);
    // The atlas every sprite draws from, so they can batch into one draw call.
    sf::Texture& GetTexture() { return mTexture; }

private:
    // Row packing in atlas px: mColMinX is the next free x, mRowMinY the current row's top and
    // mRowMaxY its bottom, where the next row starts.
    int mRowMinY, mRowMaxY, mColMinX;
    // Sprites point at this atlas, so do not copy or move the manager once sprites exist.
    sf::Texture mTexture;
    std::unordered_map<std::string, SpriteID> mSpriteMap;
    // A SpriteID is an index into this vector.
    std::vector<sf::Sprite> mSprites;
};

}  // namespace ECSEngine
