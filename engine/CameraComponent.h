#pragma once

#include "Entity.h"
#include "MathUtil.h"

namespace ECSEngine {
struct CameraComponent {
    EntityID target = kNullEntity;
    Point2D targetOffset;
    Point2D position;
    Point2D deadZone{0.f, 0.f};
    float followSpeed = 6.f;
    float worldUnitsPerPixel = 1.f;
    Rect bounds;
    bool snapNextFrame = true;

    float CurrentShake() const {
        return shakeDuration > 0.f ? shakeMagnitude * shakeTime / shakeDuration : 0.f;
    }
    void Shake(float magnitude, float duration) {
        if (magnitude >= CurrentShake()) {
            shakeMagnitude = magnitude;
            shakeDuration = duration;
            shakeTime = duration;
        }
    }
    float shakeMagnitude = 0.f;
    float shakeDuration = 0.f;
    float shakeTime = 0.f;
};
}
