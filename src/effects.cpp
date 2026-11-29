// effects.cpp — particles and other effects.
#include "effects.h"
#include <algorithm>
#include <cmath>

// Random number between a and b (with decimals)
static float randf(float a, float b) { return a + (b - a) * GetRandomValue(0, 10000) / 10000.0f; }

void Effects::clear() {
    particles.clear();
    texts.clear();
    shakePower = 0;
}

void Effects::update(float dt) {
    for (Particle& p : particles) {
        p.vel.y += p.gravity * dt;
        p.pos.x += p.vel.x * dt;
        p.pos.y += p.vel.y * dt;
        p.life  -= dt;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(),
                                   [](const Particle& p) { return p.life <= 0; }),
                    particles.end());

    for (FloatText& t : texts) {
        t.pos.y -= 40 * dt;   // the numbers float up
        t.life  -= dt;
    }
    texts.erase(std::remove_if(texts.begin(), texts.end(),
                               [](const FloatText& t) { return t.life <= 0; }),
                texts.end());

    shakePower = std::fmax(0.0f, shakePower - 40 * dt);   // the shake calms down on its own
}

void Effects::sparks(Vector2 pos, int count, Color color) {
    for (int i = 0; i < count; i++) {
        Particle p;
        float a = randf(0, 2 * PI), speed = randf(80, 320);
        p.pos = pos;
        p.vel = {std::cos(a) * speed, std::sin(a) * speed};
        p.maxLife = p.life = randf(0.12f, 0.35f);
        p.size = randf(1.5f, 3.0f);
        p.gravity = 600;
        p.color = color;
        particles.push_back(p);
    }
}

void Effects::burst(Vector2 pos, Color armor) {
    // Armor pieces that fly off and fall
    for (int i = 0; i < 18; i++) {
        Particle p;
        float a = randf(-PI, 0), speed = randf(120, 380);   // upwards and to the sides
        p.pos = {pos.x + randf(-8, 8), pos.y + randf(-12, 12)};
        p.vel = {std::cos(a) * speed, std::sin(a) * speed};
        p.maxLife = p.life = randf(0.5f, 0.9f);
        p.size = randf(2.5f, 5.0f);
        p.gravity = 900;
        p.color = (i % 3 == 0) ? Color{60, 60, 65, 255} : armor;
        particles.push_back(p);
    }
    // Smoke that rises slowly
    for (int i = 0; i < 10; i++) {
        Particle p;
        p.pos = {pos.x + randf(-14, 14), pos.y + randf(-14, 14)};
        p.vel = {randf(-20, 20), randf(-60, -20)};
        p.maxLife = p.life = randf(0.6f, 1.1f);
        p.size = randf(6, 11);
        p.color = {90, 100, 100, 140};
        particles.push_back(p);
    }
    sparks(pos, 12, {255, 200, 90, 255});
}

void Effects::text(Vector2 pos, const std::string& t, Color c) {
    texts.push_back({pos, t, c, 0.9f});
}

void Effects::shake(float power) { shakePower = std::fmax(shakePower, power); }

Vector2 Effects::shakeOffset() const {
    if (shakePower <= 0) return {0, 0};
    return {randf(-shakePower, shakePower), randf(-shakePower, shakePower)};
}

void Effects::draw() const {
    for (const Particle& p : particles) {
        Color c = p.color;
        c.a = (unsigned char)(c.a * (p.life / p.maxLife));   // they fade out
        DrawCircleV(p.pos, p.size, c);
    }
    for (const FloatText& t : texts) {
        Color c = t.color;
        c.a = (unsigned char)(255 * std::fmin(1.0f, t.life / 0.4f));
        int w = MeasureText(t.text.c_str(), 22);
        DrawText(t.text.c_str(), (int)t.pos.x - w / 2 + 2, (int)t.pos.y + 2, 22, Color{0, 0, 0, c.a});  // shadow
        DrawText(t.text.c_str(), (int)t.pos.x - w / 2, (int)t.pos.y, 22, c);
    }
}
