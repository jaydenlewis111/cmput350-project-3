#pragma once

#include <cmath>
#include <string>

#include "CameraComponent.h"
#include "EngineView.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "Scene.h"
#include "SystemManager.h"

namespace ECSEngine {
template <typename... Components>
class CameraSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "CameraSystem";
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        WindowManager& wm = scene->GetWindowManager();
        const float dt = engine->GetDeltaTime();

        em.template ForEach<CameraComponent>([&](EntityID, CameraComponent& cam) {
            wm.SetWorldScale(cam.worldUnitsPerPixel);
            if (auto* loc = em.template TryGetComponent<LocationComponent>(cam.target)) {
                const Point2D goal = loc->loc + cam.targetOffset;
                Point2D desired = cam.position;
                if (goal.x > desired.x + cam.deadZone.x) desired.x = goal.x - cam.deadZone.x;
                if (goal.x < desired.x - cam.deadZone.x) desired.x = goal.x + cam.deadZone.x;
                if (goal.y > desired.y + cam.deadZone.y) desired.y = goal.y - cam.deadZone.y;
                if (goal.y < desired.y - cam.deadZone.y) desired.y = goal.y + cam.deadZone.y;
                if (cam.snapNextFrame || cam.followSpeed <= 0.f) {
                    cam.position = goal;
                    cam.snapNextFrame = false;
                } else {
                    const float t = 1.f - std::exp(-cam.followSpeed * dt);
                    cam.position += (desired - cam.position) * t;
                }
            }

            if (cam.bounds.width > 0.f && cam.bounds.height > 0.f) {
                const Point2D half = wm.GetSceneSize() * (0.5f * cam.worldUnitsPerPixel);
                cam.position.x = cam.bounds.width > half.x * 2
                                     ? Clamp(cam.position.x, cam.bounds.Left() + half.x,
                                             cam.bounds.Right() - half.x)
                                     : cam.bounds.Center().x;
                cam.position.y = cam.bounds.height > half.y * 2
                                     ? Clamp(cam.position.y, cam.bounds.Top() + half.y,
                                             cam.bounds.Bottom() - half.y)
                                     : cam.bounds.Center().y;
            }

            Point2D shake;
            if (cam.shakeTime > 0.f) {
                const float strength = cam.CurrentShake();
                shake = Point2D(Random::Float(-strength, strength), Random::Float(-strength, strength));
                cam.shakeTime = std::max(0.f, cam.shakeTime - dt);
            }
            wm.SetWorldCenter(cam.position + shake);
        });
        return kContinue;
    }
};
}
