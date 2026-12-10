#pragma once

#include <memory>
#include <string>

#include "MathUtil.h"
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {
// Window coords: window pixels. Scene coords: pixels from the scene rect's top-left.
// World coords: game units; the world centre maps to the scene centre.
class WindowManager {
public:
    WindowManager(unsigned int width, unsigned int height, const std::string& title);
    explicit WindowManager(std::shared_ptr<sf::RenderWindow> window);
    ~WindowManager() = default;

    std::shared_ptr<sf::RenderWindow> GetWindow() const;
    sf::RenderWindow& GetRenderWindow() const { return *mWindow; }
    Rect GetWindowBounds() const;

    // Ratios of the window (0..1). Drawing is clipped to it. Also resets the camera.
    void SetSceneRect(const Rect& normalizedRect);
    const Rect& GetSceneRect() const { return mSceneRect; }
    Rect GetScenePixelRect() const;
    Point2D GetSceneSize() const;

    void SetCamera(const Point2D& worldPt, const Point2D& scenePt);
    void SetWorldCenter(const Point2D& worldCenter);
    void SetWorldRect(const Rect& worldCameraRect);
    void SetWorldScale(float worldUnitsPerPixel);
    Point2D GetWorldCenter() const;
    float GetWorldScale() const;
    Rect GetVisibleWorldRect(const Point2D& parallax = {1.f, 1.f}) const;

    float WindowToWorld(float x) const;
    float WorldToWindow(float x) const;
    Rect WindowToWorld(const Rect& rect) const;
    Rect WorldToWindow(const Rect& rect) const;
    Point2D WorldToWindow(const Point2D& pt) const;
    Point2D WindowToWorld(const Point2D& pt) const;
    Point2D WorldToScene(const Point2D& pt) const;
    Point2D SceneToWorld(const Point2D& pt) const;
    Point2D SceneToWindow(const Point2D& pt) const;
    Point2D WindowToScene(const Point2D& pt) const;

    sf::View GetWorldView(const Point2D& parallax = {1.f, 1.f}) const;
    sf::View GetSceneView() const;
    sf::View GetWindowView() const;

    void DebugDrawRect(const Rect& r, int red, int green, int blue, int alpha = 255);
    void DebugFrameRect(const Rect& r, int red, int green, int blue, int alpha = 255);

private:
    sf::View ClipToScene(sf::View view) const;
    Point2D SnappedCenter(const Point2D& parallax) const;

    std::shared_ptr<sf::RenderWindow> mWindow;
    Rect mSceneRect{{0.f, 0.f}, 1.f, 1.f};
    Point2D mWorldCenter;
    float mWorldScale = 1.f;
};
}
