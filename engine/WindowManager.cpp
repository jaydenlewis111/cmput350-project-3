#include "WindowManager.h"

#include <cmath>

namespace ECSEngine {
WindowManager::WindowManager(unsigned int width, unsigned int height, const std::string& title)
    : mWindow(std::make_shared<sf::RenderWindow>(sf::VideoMode({width, height}), title,
                                                 sf::Style::Titlebar | sf::Style::Close)) {
    mWorldCenter = GetSceneSize() * 0.5f;
}

WindowManager::WindowManager(std::shared_ptr<sf::RenderWindow> window)
    : mWindow(std::move(window)) {
    mWorldCenter = GetSceneSize() * 0.5f;
}

std::shared_ptr<sf::RenderWindow> WindowManager::GetWindow() const { return mWindow; }

Rect WindowManager::GetWindowBounds() const {
    const sf::Vector2u size = mWindow->getSize();
    return Rect(0.f, 0.f, static_cast<float>(size.x), static_cast<float>(size.y));
}

void WindowManager::SetSceneRect(const Rect& normalizedRect) {
    mSceneRect = normalizedRect;
    mWorldCenter = GetSceneSize() * 0.5f * mWorldScale;
}

Rect WindowManager::GetScenePixelRect() const {
    const Rect window = GetWindowBounds();
    return Rect(mSceneRect.topLeft.x * window.width, mSceneRect.topLeft.y * window.height,
                mSceneRect.width * window.width, mSceneRect.height * window.height);
}

Point2D WindowManager::GetSceneSize() const { return GetScenePixelRect().Size(); }

void WindowManager::SetCamera(const Point2D& worldPt, const Point2D& scenePt) {
    const Point2D half = GetSceneSize() * 0.5f;
    mWorldCenter = worldPt - (scenePt - half) * mWorldScale;
}

void WindowManager::SetWorldCenter(const Point2D& worldCenter) { mWorldCenter = worldCenter; }

void WindowManager::SetWorldRect(const Rect& worldCameraRect) {
    const Point2D size = GetSceneSize();
    if (size.x <= 0 || size.y <= 0) return;
    mWorldScale = std::max(worldCameraRect.width / size.x, worldCameraRect.height / size.y);
    mWorldCenter = worldCameraRect.Center();
}

void WindowManager::SetWorldScale(float worldUnitsPerPixel) {
    if (worldUnitsPerPixel > 0) mWorldScale = worldUnitsPerPixel;
}

Point2D WindowManager::GetWorldCenter() const { return mWorldCenter; }

float WindowManager::GetWorldScale() const { return mWorldScale; }

Rect WindowManager::GetVisibleWorldRect(const Point2D& parallax) const {
    const Point2D center = SnappedCenter(parallax);
    const Point2D size = GetSceneSize() * mWorldScale;
    return Rect(center - size * 0.5f, size.x, size.y);
}

float WindowManager::WindowToWorld(float x) const { return x * mWorldScale; }

float WindowManager::WorldToWindow(float x) const { return x / mWorldScale; }

Point2D WindowManager::WorldToScene(const Point2D& pt) const {
    return (pt - mWorldCenter) / mWorldScale + GetSceneSize() * 0.5f;
}

Point2D WindowManager::SceneToWorld(const Point2D& pt) const {
    return (pt - GetSceneSize() * 0.5f) * mWorldScale + mWorldCenter;
}

Point2D WindowManager::SceneToWindow(const Point2D& pt) const {
    return pt + GetScenePixelRect().topLeft;
}

Point2D WindowManager::WindowToScene(const Point2D& pt) const {
    return pt - GetScenePixelRect().topLeft;
}

Point2D WindowManager::WorldToWindow(const Point2D& pt) const {
    return SceneToWindow(WorldToScene(pt));
}

Point2D WindowManager::WindowToWorld(const Point2D& pt) const {
    return SceneToWorld(WindowToScene(pt));
}

Rect WindowManager::WindowToWorld(const Rect& rect) const {
    return Rect(WindowToWorld(rect.topLeft), WindowToWorld(rect.width), WindowToWorld(rect.height));
}

Rect WindowManager::WorldToWindow(const Rect& rect) const {
    return Rect(WorldToWindow(rect.topLeft), WorldToWindow(rect.width), WorldToWindow(rect.height));
}

Point2D WindowManager::SnappedCenter(const Point2D& parallax) const {
    const Point2D size = GetSceneSize();
    const Point2D c(mWorldCenter.x * parallax.x, mWorldCenter.y * parallax.y);
    const float x = std::round(c.x / mWorldScale - size.x * 0.5f) + size.x * 0.5f;
    const float y = std::round(c.y / mWorldScale - size.y * 0.5f) + size.y * 0.5f;
    return Point2D(x * mWorldScale, y * mWorldScale);
}

sf::View WindowManager::ClipToScene(sf::View view) const {
    const sf::FloatRect ratio({mSceneRect.topLeft.x, mSceneRect.topLeft.y},
                              {mSceneRect.width, mSceneRect.height});
    view.setViewport(ratio);
    view.setScissor(ratio);
    return view;
}

sf::View WindowManager::GetWorldView(const Point2D& parallax) const {
    const Point2D center = SnappedCenter(parallax);
    const Point2D size = GetSceneSize() * mWorldScale;
    return ClipToScene(sf::View({center.x, center.y}, {size.x, size.y}));
}

sf::View WindowManager::GetSceneView() const {
    const Point2D size = GetSceneSize();
    return ClipToScene(sf::View({size.x * 0.5f, size.y * 0.5f}, {size.x, size.y}));
}

sf::View WindowManager::GetWindowView() const {
    const Rect window = GetWindowBounds();
    return sf::View({window.width * 0.5f, window.height * 0.5f}, {window.width, window.height});
}

void WindowManager::DebugDrawRect(const Rect& r, int red, int green, int blue, int alpha) {
    sf::RectangleShape shape({r.width, r.height});
    shape.setPosition({r.topLeft.x, r.topLeft.y});
    shape.setFillColor(sf::Color(static_cast<std::uint8_t>(red), static_cast<std::uint8_t>(green),
                                 static_cast<std::uint8_t>(blue), static_cast<std::uint8_t>(alpha)));
    const sf::View previous = mWindow->getView();
    mWindow->setView(GetWorldView());
    mWindow->draw(shape);
    mWindow->setView(previous);
}

void WindowManager::DebugFrameRect(const Rect& r, int red, int green, int blue, int alpha) {
    sf::RectangleShape shape({r.width, r.height});
    shape.setPosition({r.topLeft.x, r.topLeft.y});
    shape.setFillColor(sf::Color::Transparent);
    shape.setOutlineThickness(-WindowToWorld(1.f));
    shape.setOutlineColor(sf::Color(static_cast<std::uint8_t>(red),
                                    static_cast<std::uint8_t>(green),
                                    static_cast<std::uint8_t>(blue),
                                    static_cast<std::uint8_t>(alpha)));
    const sf::View previous = mWindow->getView();
    mWindow->setView(GetWorldView());
    mWindow->draw(shape);
    mWindow->setView(previous);
}
}
