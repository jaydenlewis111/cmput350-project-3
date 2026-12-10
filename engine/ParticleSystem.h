#pragma once

#include <cmath>
#include <string>

#include "EngineView.h"
#include "LocationComponent.h"
#include "ParticleComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "SystemManager.h"

namespace ECSEngine {
template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        const float dt = engine->GetDeltaTime();

        em.template ForEach<LocationComponent, EmitterComponent>(
            [&](EntityID, LocationComponent& loc, EmitterComponent& emitter) {
                if (!emitter.active) return;
                emitter.accumulator += emitter.rate * dt;
                const int count = static_cast<int>(emitter.accumulator);
                emitter.accumulator -= static_cast<float>(count);
                if (count > 0) SpawnParticles(em, loc.loc + emitter.offset, emitter.params, count);
            });

        em.template ForEach<ParticleComponent, SpriteComponent>(
            [&](EntityID id, ParticleComponent& particle, SpriteComponent& sprite) {
                particle.age += dt;
                if (particle.age >= particle.lifetime) {
                    em.RemoveEntity(id);
                    return;
                }
                const float t = particle.age / particle.lifetime;
                const float size = Lerp(particle.startSize, particle.endSize, t);
                sprite.bounds = Rect(-size * 0.5f, -size * 0.5f, size, size);
                sprite.color = LerpColor(particle.startColor, particle.endColor, t);
                sprite.rotation += particle.spin * dt;
                if (particle.drag > 0.f) {
                    if (auto* move = em.template TryGetComponent<MovementComponent>(id)) {
                        move->velocity *= std::exp(-particle.drag * dt);
                    }
                }
            });
        return kContinue;
    }

private:
    static sf::Color LerpColor(sf::Color a, sf::Color b, float t) {
        auto mix = [t](std::uint8_t x, std::uint8_t y) {
            return static_cast<std::uint8_t>(Lerp(static_cast<float>(x), static_cast<float>(y), t));
        };
        return sf::Color(mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a));
    }
};
}
