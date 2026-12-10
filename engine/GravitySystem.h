#pragma once

#include <string>

#include "EngineView.h"
#include "LocationComponent.h"
#include "Scene.h"
#include "SystemManager.h"

namespace ECSEngine {
template <typename... Components>
class GravitySystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("GravitySystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        const float dt = engine->GetDeltaTime();
        scene->GetEntityManager().template ForEach<MovementComponent, GravityComponent>(
            [dt](EntityID, MovementComponent& move, GravityComponent& gravity) {
                move.velocity += gravity.acceleration * (gravity.scale * dt);
                if (move.velocity.y > gravity.maxFallSpeed) move.velocity.y = gravity.maxFallSpeed;
            });
        return kContinue;
    }
};
}
