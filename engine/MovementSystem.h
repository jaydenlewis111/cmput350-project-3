#pragma once

#include <string>

#include "EngineView.h"
#include "LocationComponent.h"
#include "Scene.h"
#include "SystemManager.h"

namespace ECSEngine {
template <typename... Components>
class MovementSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("MovementSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        const float dt = engine->GetDeltaTime();
        scene->GetEntityManager().template ForEach<LocationComponent, MovementComponent>(
            [dt](EntityID, LocationComponent& location, MovementComponent& move) {
                location.prevLoc = location.loc;
                location.loc += move.velocity * dt;
            });
        return kContinue;
    }
};
}
