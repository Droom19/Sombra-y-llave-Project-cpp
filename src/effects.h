// effects.h — visual effects: sparks, particles, damage numbers and camera shake.
#pragma once
#include <string>
#include <vector>
#include "raylib.h"

struct Particle {
    Vector2 pos{0, 0}, vel{0, 0};
    float life = 0, maxLife = 1;   // seconds left / total lifetime
    float size = 2;
    float gravity = 0;             // px/s² downwards
    Color color = WHITE;
};

struct FloatText {
    Vector2 pos{0, 0};
    std::string text;
    Color color = WHITE;
    float life = 0;
};

class Effects {
public:
    void clear();
    void update(float dt);

    void sparks(Vector2 pos, int count, Color color);        // sparks (bullet against metal)
    void burst(Vector2 pos, Color armor);                    // when an enemy is eliminated
    void text(Vector2 pos, const std::string& t, Color c);   // floating number ("-3")
    void shake(float power);                                 // camera shake (px)

    Vector2 shakeOffset() const;   // camera offset for this frame
    void draw() const;             // draws in world coordinates

private:
    std::vector<Particle>  particles;
    std::vector<FloatText> texts;
    float shakePower = 0;
};
