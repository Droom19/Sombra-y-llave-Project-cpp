// combat.h — balas del jugador y de los enemigos.
#pragma once
#include <vector>
#include "raylib.h"

class Level;

struct Bullet {
    Vector2 pos{0, 0};
    Vector2 vel{0, 0};
    bool  fromPlayer = false;  // quién disparó (las balas no dañan a su propio bando)
    int   damage = 0;
    float life   = 2.0f;       // segundos antes de desaparecer
    bool  alive  = true;
};

// Crea una bala que sale de 'from' con ángulo 'angle' (radianes)
Bullet makeBullet(Vector2 from, float angle, float speed, bool fromPlayer, int damage);

// Mueve las balas y elimina las que chocan con un muro o caducan.
// En 'wallHits' se guardan los puntos donde alguna bala pegó contra un muro (para las chispas).
void updateBullets(std::vector<Bullet>& bullets, const Level& level, float dt,
                   std::vector<Vector2>& wallHits);

void drawBullets(const std::vector<Bullet>& bullets);
