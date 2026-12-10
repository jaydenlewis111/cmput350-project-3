#pragma once

#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {
struct ParticleParams {
    SpriteID sprite = SpriteManager::kWhiteSprite;
    int layer = 40;
    bool additive = false;
    sf::Shader* shader = nullptr;
    float minLife = 0.4f, maxLife = 0.8f;
    float minSpeed = 50.f, maxSpeed = 150.f;
    float minAngle = 0.f, maxAngle = 360.f;
    float gravity = 0.f;
    float drag = 0.f;
    float spin = 0.f;
    float startSize = 8.f, endSize = 0.f;
    sf::Color startColor = sf::Color::White;
    sf::Color endColor = sf::Color(255, 255, 255, 0);
    Point2D spawnJitter;
};

struct ParticleComponent {
    float age = 0.f;
    float lifetime = 1.f;
    float startSize = 8.f, endSize = 0.f;
    sf::Color startColor = sf::Color::White;
    sf::Color endColor = sf::Color::Transparent;
    float spin = 0.f;
    float drag = 0.f;
};

struct EmitterComponent {
    ParticleParams params;
    float rate = 10.f;
    Point2D offset;
    bool active = true;
    float accumulator = 0.f;
};

template <typename EM>
void SpawnParticles(EM& em, const Point2D& pos, const ParticleParams& p, int count) {
    for (int i = 0; i < count; ++i) {
        EntityID id = em.CreateEntity("particle");
        const Point2D jitter(Random::Float(-p.spawnJitter.x, p.spawnJitter.x),
                             Random::Float(-p.spawnJitter.y, p.spawnJitter.y));
        em.AddComponent(id, LocationComponent(pos + jitter));
        const float angle = Random::Float(p.minAngle, p.maxAngle) * kPi / 180.f;
        const float speed = Random::Float(p.minSpeed, p.maxSpeed);
        em.AddComponent(id, MovementComponent({std::cos(angle) * speed, std::sin(angle) * speed}));
        if (p.gravity != 0.f) em.AddComponent(id, GravityComponent({0.f, p.gravity}, 2000.f));

        SpriteComponent sprite(p.sprite, Rect(-p.startSize * 0.5f, -p.startSize * 0.5f,
                                              p.startSize, p.startSize),
                               p.layer);
        sprite.color = p.startColor;
        sprite.additive = p.additive;
        sprite.shader = p.shader;
        sprite.rotation = Random::Float(0.f, 360.f);
        em.AddComponent(id, sprite);

        ParticleComponent particle;
        particle.lifetime = Random::Float(p.minLife, p.maxLife);
        particle.startSize = p.startSize;
        particle.endSize = p.endSize;
        particle.startColor = p.startColor;
        particle.endColor = p.endColor;
        particle.spin = Random::Float(-p.spin, p.spin);
        particle.drag = p.drag;
        em.AddComponent(id, particle);
    }
}
}
