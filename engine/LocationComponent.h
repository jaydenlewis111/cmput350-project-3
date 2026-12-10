#pragma once

#include "MathUtil.h"

namespace ECSEngine {
struct LocationComponent {
    LocationComponent(Point2D location = {}) : loc(location), prevLoc(location) {}

    void Teleport(const Point2D& location) {
        loc = location;
        prevLoc = location;
    }

    Point2D loc;
    Point2D prevLoc;
};

struct MovementComponent {
    MovementComponent(Point2D v = {}) : velocity(v) {}
    Point2D velocity;
};

struct GravityComponent {
    GravityComponent(Point2D acceleration = {0.f, 2200.f}, float maxFallSpeed = 1100.f)
        : acceleration(acceleration), maxFallSpeed(maxFallSpeed) {}
    Point2D acceleration;
    float maxFallSpeed;
    float scale = 1.f;
};
}
