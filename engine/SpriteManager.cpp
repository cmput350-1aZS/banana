#include "SpriteManager.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include <SFML/Graphics/Image.hpp>

namespace ECSEngine {

SpriteManager::SpriteManager() {
    mRowMinY = 0;
    mRowMaxY = 0;
    mColMinX = 0;

    // 4096 px square, large enough for every loaded sprite.
    if (!mTexture.resize({4096, 4096})) {
        throw std::runtime_error("Could not create the sprite atlas");
    }
}

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    // ints, to compare with mColMinX and mRowMinY without sign warnings.
    int width = static_cast<int>(sourceRect.width);
    int height = static_cast<int>(sourceRect.height);

    // No room left on this row: start a new row under the tallest sprite.
    if (mColMinX + width > static_cast<int>(mTexture.getSize().x)) {
        mRowMinY = mRowMaxY;
        mColMinX = 0;
    }

    // Checked after the row move, which decides where the sprite sits.
    if (mRowMinY + height > static_cast<int>(mTexture.getSize().y)) {
        throw std::runtime_error("too large of height");
    }

    // area is the part of the PNG that holds this sprite.
    sf::Image source(texturePath);
    sf::IntRect area(
        {static_cast<int>(sourceRect.topLeft.x), static_cast<int>(sourceRect.topLeft.y)},
        {width, height});

    sf::Vector2u sourceSize = source.getSize();

    if (area.position.x < 0 || area.position.y < 0 ||
        area.size.x <= 0 || area.size.y <= 0 ||
        area.position.x + area.size.x > static_cast<int>(sourceSize.x) ||
        area.position.y + area.size.y > static_cast<int>(sourceSize.y)) {

        throw std::runtime_error(
            "invalid sprite rectangle in: " + texturePath +
            "\nsource image size: " +
            std::to_string(sourceSize.x) + " x " +
            std::to_string(sourceSize.y) +
            "\nrequested rectangle: " +
            std::to_string(area.position.x) + ", " +
            std::to_string(area.position.y) + ", " +
            std::to_string(area.size.x) + ", " +
            std::to_string(area.size.y));
    }

    // A Texture can't update from part of an Image, so cut the sprite out into its own Image.
    sf::Image piece(sf::Vector2u(
        static_cast<unsigned>(width),
        static_cast<unsigned>(height)));

    if (!piece.copy(source, {0, 0}, area)) {
        throw std::runtime_error("failed to copy image: " + texturePath);
    }

    mTexture.update(piece, {static_cast<unsigned>(mColMinX), static_cast<unsigned>(mRowMinY)});

    mColMinX += width;
    mRowMaxY = std::max(mRowMaxY, mRowMinY + height);

    // mColMinX has already moved past the sprite, so its left edge is mColMinX - width.
    sf::IntRect placed({mColMinX - width, mRowMinY}, {width, height});

    mSprites.emplace_back(mTexture, placed);

    return mSprites.size() - 1;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    if (id >= mSprites.size()) {
        throw std::out_of_range("Invalid sprite ID");
    }
    return mSprites[id];
}

}  // namespace ECSEngine
