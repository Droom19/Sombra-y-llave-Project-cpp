// combat.cpp — movimiento y dibujo de las balas.
#include "combat.h"
#include <algorithm>
#include <cmath>
#include "config.h"
#include "level.h"

Bullet makeBullet(Vector2 from, float angle, float speed, bool fromPlayer, int damage) {
    Bullet b;
    b.pos = from;
    b.vel = {std::cos(angle) * speed, std::sin(angle) * speed};
    b.fromPlayer = fromPlayer;
    b.damage = damage;
    return b;
}

void updateBullets(std::vector<Bullet>& bullets, const Level& level, float dt,
                   std::vector<Vector2>& wallHits) {
    wallHits.clear();
    for (Bullet& b : bullets) {
        b.pos.x += b.vel.x * dt;
        b.pos.y += b.vel.y * dt;
        b.life -= dt;
        int tx = (int)std::floor(b.pos.x / cfg::TILE);
        int ty = (int)std::floor(b.pos.y / cfg::TILE);
        if (level.isSolid(tx, ty)) {
            b.alive = false;
            wallHits.push_back(b.pos);
        } else if (b.life <= 0) {
            b.alive = false;
        }
    }
    // Borrar las balas muertas (idiom "erase-remove" de C++)
    bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
                                 [](const Bullet& b) { return !b.alive; }),
                  bullets.end());
}

void drawBullets(const std::vector<Bullet>& bullets) {
    for (const Bullet& b : bullets) {
        // Un trazo corto en la dirección del movimiento
        float len = std::hypot(b.vel.x, b.vel.y);
        Vector2 tail = {b.pos.x - b.vel.x / len * 14, b.pos.y - b.vel.y / len * 14};
        Color c = b.fromPlayer ? Color{140, 220, 255, 255} : Color{255, 90, 60, 255};
        DrawLineEx(tail, b.pos, 3, c);
    }
}
