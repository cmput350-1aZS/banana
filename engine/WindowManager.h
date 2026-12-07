#pragma once

#include <unordered_map>
#include <memory>
#include <string>

#include "MathUtil.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

class WindowManager {
public:
    WindowManager(unsigned int width, unsigned int height, const std::string& title);
    /**
     * @brief Borrows an existing window instead of creating one.
     *
     * Each scene builds its own WindowManager from the engine's window, so every scene draws into
     * the same window but keeps its own camera (world center and scale).
     *
     * @param window The window to share. It must not be null.
     */
    WindowManager(std::shared_ptr<sf::RenderWindow> window);
    ~WindowManager() = default;
    std::shared_ptr<sf::RenderWindow> GetWindow() const;
    Rect GetWindowBounds() const;

    void SetCamera(const Point2D& worldPt, const Point2D& screenPt);
    void SetWorldCenter(const Point2D& worldCenter);
    void SetWorldRect(const Rect& worldCameraRect);
    void SetWorldScale(float worldUnitsPerPixel);
    Point2D GetWorldCenter() const;
    float GetWorldScale() const;

    float WindowToWorld(float x) const;
    float WorldToWindow(float x) const;
    Rect WindowToWorld(const Rect& rect) const;
    Rect WorldToWindow(const Rect& rect) const;
    Point2D WorldToWindow(const Point2D& pt) const;
    Point2D WindowToWorld(const Point2D& pt) const;

    void DebugDrawRect(const Rect& r, int red, int green, int blue, int alpha = 255);
    void DebugFrameRect(const Rect& r, int red, int green, int blue, int alpha = 255);

    static constexpr float kVirtualWidth = 1024.0f;
    static constexpr float kVirtualHeight = 768.0f;

    void UpdateViewport();
private:
    std::shared_ptr<sf::RenderWindow> mWindow;
    Point2D mWorldCenter;
    float mWorldScale = 1.0f;
    sf::View mView;
};

}  // namespace ECSEngine
