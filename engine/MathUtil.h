#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <random>

namespace ECSEngine {
constexpr float kPi = 3.14159265358979f;

struct Point2D {
    float x, y;
    Point2D(float x = 0, float y = 0) : x(x), y(y) {}
    Point2D(int x, int y) : x(static_cast<float>(x)), y(static_cast<float>(y)) {}

    Point2D operator+(const Point2D& rhs) const { return {x + rhs.x, y + rhs.y}; }
    Point2D operator-(const Point2D& rhs) const { return {x - rhs.x, y - rhs.y}; }
    Point2D operator*(float s) const { return {x * s, y * s}; }
    Point2D operator/(float s) const { return {x / s, y / s}; }
    Point2D& operator+=(const Point2D& rhs) {
        x += rhs.x;
        y += rhs.y;
        return *this;
    }
    Point2D& operator-=(const Point2D& rhs) {
        x -= rhs.x;
        y -= rhs.y;
        return *this;
    }
    Point2D& operator*=(float s) {
        x *= s;
        y *= s;
        return *this;
    }
    bool operator==(const Point2D& rhs) const { return x == rhs.x && y == rhs.y; }
    bool operator!=(const Point2D& rhs) const { return !(*this == rhs); }

    float Length() const { return std::sqrt(x * x + y * y); }
};

[[maybe_unused]] static std::ostream& operator<<(std::ostream& os, const Point2D& p) {
    os << "(" << p.x << ", " << p.y << ")";
    return os;
}

[[maybe_unused]] static Point2D operator*(float number, const Point2D& rhs) {
    return Point2D(number * rhs.x, number * rhs.y);
}

inline float Distance(const Point2D& a, const Point2D& b) { return (a - b).Length(); }

struct Line {
    Point2D p1, p2;

    Line(Point2D p1 = {0, 0}, Point2D p2 = {0, 0}) : p1(p1), p2(p2) {}
    Line(float x1, float y1, float x2, float y2) : p1(x1, y1), p2(x2, y2) {}
};

[[maybe_unused]] static std::ostream& operator<<(std::ostream& os, const Line& l) {
    os << "L{" << l.p1 << ", " << l.p2 << "}";
    return os;
}

struct Circle {
    Point2D center;
    float radius;

    Circle(Point2D c = {0, 0}, float r = 0) : center(c), radius(r) {}
    Circle(float x, float y, float r) : center(x, y), radius(r) {}
};

struct Rect {
    Point2D topLeft;
    float width = 0, height = 0;

    Rect() = default;
    Rect(Point2D tl, float w, float h) : topLeft(tl), width(w), height(h) {}
    Rect(float x, float y, float w, float h) : topLeft(x, y), width(w), height(h) {}

    float Left() const { return topLeft.x; }
    float Top() const { return topLeft.y; }
    float Right() const { return topLeft.x + width; }
    float Bottom() const { return topLeft.y + height; }
    Point2D Center() const { return {topLeft.x + width * 0.5f, topLeft.y + height * 0.5f}; }
    Point2D Size() const { return {width, height}; }

    Rect Offset(const Point2D& delta) const { return {topLeft + delta, width, height}; }
    Rect Expanded(float amount) const {
        return {topLeft - Point2D(amount, amount), width + 2 * amount, height + 2 * amount};
    }

    bool Contains(const Point2D& p) const {
        return p.x >= Left() && p.x < Right() && p.y >= Top() && p.y < Bottom();
    }
    bool Intersects(const Rect& o) const {
        return Left() < o.Right() && o.Left() < Right() && Top() < o.Bottom() &&
               o.Top() < Bottom();
    }
};

[[maybe_unused]] static std::ostream& operator<<(std::ostream& os, const Rect& r) {
    os << "R{" << r.topLeft << ", " << r.width << "x" << r.height << "}";
    return os;
}

template <typename T>
T Clamp(T v, T lo, T hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }

inline float Approach(float current, float target, float maxDelta) {
    if (current < target) return std::min(current + maxDelta, target);
    return std::max(current - maxDelta, target);
}

class Random {
public:
    static float Float(float lo, float hi) {
        std::uniform_real_distribution<float> dist(lo, hi);
        return dist(Engine());
    }
    static int Int(int lo, int hi) {
        std::uniform_int_distribution<int> dist(lo, hi);
        return dist(Engine());
    }

private:
    static std::mt19937& Engine() {
        static std::mt19937 engine(350u);
        return engine;
    }
};
}
