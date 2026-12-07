#include "WindowManager.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace ECSEngine {

WindowManager::WindowManager(unsigned int width, unsigned int height,
                             const std::string& title)
    : mWindow(std::make_shared<sf::RenderWindow>(
          sf::VideoMode({width, height}), title)),
      mWorldCenter(kVirtualWidth / 2.0f, kVirtualHeight / 2.0f),
      mWorldScale(1.0f) {
    UpdateViewport();
}

WindowManager::WindowManager(std::shared_ptr<sf::RenderWindow> window)
    : mWindow(window),
      mWorldCenter(kVirtualWidth / 2.0f, kVirtualHeight / 2.0f),
      mWorldScale(1.0f) {
    UpdateViewport();
}

void WindowManager::UpdateViewport() {
    sf::Vector2u size = mWindow->getSize();

    if (size.x == 0 || size.y == 0) {
        return;
    }

    float windowAspect =
        static_cast<float>(size.x) / static_cast<float>(size.y);

    float virtualAspect = kVirtualWidth / kVirtualHeight;

    float viewportWidth = 1.0f;
    float viewportHeight = 1.0f;
    float viewportLeft = 0.0f;
    float viewportTop = 0.0f;

    // keep the original aspect ratio
    if (windowAspect > virtualAspect) {
        viewportWidth = virtualAspect / windowAspect;
        viewportLeft = (1.0f - viewportWidth) / 2.0f;
    } else {
        viewportHeight = windowAspect / virtualAspect;
        viewportTop = (1.0f - viewportHeight) / 2.0f;
    }

    // use the fixed 1024 x 768 game coordinates
    mView.setSize({kVirtualWidth, kVirtualHeight});
    mView.setCenter({kVirtualWidth / 2.0f, kVirtualHeight / 2.0f});

    // centre the game inside the actual window
    mView.setViewport(sf::FloatRect(
        {viewportLeft, viewportTop},
        {viewportWidth, viewportHeight}
    ));

    mWindow->setView(mView);
}

std::shared_ptr<sf::RenderWindow> WindowManager::GetWindow() const { return mWindow; }

Rect WindowManager::GetWindowBounds() const {
    return {{0, 0}, kVirtualWidth, kVirtualHeight};
}

void WindowManager::DebugDrawRect(const Rect& r, int red, int green, int blue, int alpha) {
    Rect windowRect = WorldToWindow(r);
    sf::RectangleShape shape({windowRect.width, windowRect.height});

    shape.setPosition({windowRect.topLeft.x, windowRect.topLeft.y});
    shape.setFillColor(sf::Color(static_cast<std::uint8_t>(std::clamp(red, 0, 255)),
                                 static_cast<std::uint8_t>(std::clamp(green, 0, 255)),
                                 static_cast<std::uint8_t>(std::clamp(blue, 0, 255)),
                                 static_cast<std::uint8_t>(std::clamp(alpha, 0, 255))));

    mWindow->draw(shape);
}

void WindowManager::DebugFrameRect(const Rect& r, int red, int green, int blue, int alpha) {
    Rect windowRect = WorldToWindow(r);

    sf::RectangleShape shape({windowRect.width, windowRect.height});

    shape.setPosition({windowRect.topLeft.x, windowRect.topLeft.y});
    shape.setFillColor(sf::Color::Transparent);
    shape.setOutlineColor(sf::Color(static_cast<std::uint8_t>(std::clamp(red, 0, 255)),
                                    static_cast<std::uint8_t>(std::clamp(green, 0, 255)),
                                    static_cast<std::uint8_t>(std::clamp(blue, 0, 255)),
                                    static_cast<std::uint8_t>(std::clamp(alpha, 0, 255))));
    shape.setOutlineThickness(1.0f);

    mWindow->draw(shape);
}

Rect WindowManager::WindowToWorld(const Rect& rect) const {
    Point2D worldTopLeft = WindowToWorld(rect.topLeft);

    return {worldTopLeft, rect.width * mWorldScale, rect.height * mWorldScale};
}

Point2D WindowManager::WindowToWorld(const Point2D& pt) const {
    return {
        (pt.x - kVirtualWidth / 2.0f) * mWorldScale + mWorldCenter.x,
        (pt.y - kVirtualHeight / 2.0f) * mWorldScale + mWorldCenter.y
    };
}

Rect WindowManager::WorldToWindow(const Rect& rect) const {
    Point2D windowTopLeft = WorldToWindow(rect.topLeft);

    return {windowTopLeft, rect.width / mWorldScale, rect.height / mWorldScale};
    // return Rect();
}

Point2D WindowManager::WorldToWindow(const Point2D& pt) const {
    return {
        (pt.x - mWorldCenter.x) / mWorldScale + kVirtualWidth / 2.0f,
        (pt.y - mWorldCenter.y) / mWorldScale + kVirtualHeight / 2.0f
    };
}

void WindowManager::SetCamera(const Point2D& worldPt, const Point2D& screenPt) {
    Point2D windowCenter(kVirtualWidth / 2.0f, kVirtualHeight / 2.0f);

    mWorldCenter = {
        worldPt.x - (screenPt.x - windowCenter.x) * mWorldScale,
        worldPt.y - (screenPt.y - windowCenter.y) * mWorldScale
    };
}

Point2D WindowManager::GetWorldCenter() const {
    return mWorldCenter;
    // return Point2D();
}

float WindowManager::GetWorldScale() const {
    return mWorldScale;
    // return 1;
}

void WindowManager::SetWorldCenter(const Point2D& worldCenter) { mWorldCenter = worldCenter; }

void WindowManager::SetWorldScale(float worldUnitsPerPixel) {
    if (worldUnitsPerPixel <= 0.0f || !std::isfinite(worldUnitsPerPixel)) {
        throw std::invalid_argument("invalid world scale");
    }

    mWorldScale = worldUnitsPerPixel;
}

void WindowManager::SetWorldRect(const Rect& worldCameraRect) {
    mWorldScale = worldCameraRect.width / kVirtualWidth;

    mWorldCenter = {
        worldCameraRect.topLeft.x + worldCameraRect.width / 2.0f,
        worldCameraRect.topLeft.y + worldCameraRect.height / 2.0f
    };
}

float WindowManager::WindowToWorld(float x) const {
    // converts horizontal window coords -> world coords
    return (x - kVirtualWidth / 2.0f) * mWorldScale + mWorldCenter.x;
    // return 0;
}

float WindowManager::WorldToWindow(float x) const {
    // converts horizontal worldcoords -> window coords
    return (x - mWorldCenter.x) / mWorldScale + kVirtualWidth / 2.0f;
    // return 0;
}

}  // namespace ECSEngine
