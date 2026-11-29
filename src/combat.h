// combat.h — player and enemy bullets.
#pragma once
#include <vector>
#include "raylib.h"

class Level;

struct Bullet {
    Vector2 pos{0, 0};
    Vector2 vel{0, 0};
    bool  fromPlayer = false;  // who fired it (bullets don't hurt their own side)
    int   damage = 0;
    float life   = 2.0f;       // seconds before it disappears
    bool  alive  = true;
};

// Creates a bullet that leaves 'from' at angle 'angle' (radians)
Bullet makeBullet(Vector2 from, float angle, float speed, bool fromPlayer, int damage);

// Moves the bullets and removes those that hit a wall or expire.
// 'wallHits' receives the points where a bullet hit a wall (for the sparks).
void updateBullets(std::vector<Bullet>& bullets, const Level& level, float dt,
                   std::vector<Vector2>& wallHits);

void drawBullets(const std::vector<Bullet>& bullets);
