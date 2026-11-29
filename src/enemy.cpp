// enemy.cpp — comportamiento de los enemigos.
#include "enemy.h"
#include <cmath>
#include "config.h"
#include "level.h"
#include "player.h"

Enemy makeEnemy(Vector2 feet, float speedFactor) {
    Enemy e;
    e.box = {feet.x - cfg::ENEMY_W / 2, feet.y - cfg::ENEMY_H, cfg::ENEMY_W, cfg::ENEMY_H};
    e.speedFactor = speedFactor;
    e.visionRange = cfg::VISION_RANGE;
    e.visionAngle = cfg::VISION_ANGLE;
    e.facing = GetRandomValue(0, 1) ? 1 : -1;
    e.glanceTimer = GetRandomValue((int)(cfg::GLANCE_MIN * 10), (int)(cfg::GLANCE_MAX * 10)) / 10.0f;
    return e;
}

Enemy makeHeavy(Vector2 feet) {
    Enemy e = makeEnemy(feet, cfg::HEAVY_SPEED_FACTOR);
    float w = cfg::ENEMY_W * cfg::HEAVY_SCALE, h = cfg::ENEMY_H * cfg::HEAVY_SCALE;
    e.box = {feet.x - w / 2, feet.y - h, w, h};
    e.isHeavy = true;
    e.hp = cfg::HEAVY_HP;
    e.fireInterval = cfg::HEAVY_FIRE_INTERVAL;
    return e;
}

Enemy makeBoss(Vector2 feet) {
    Enemy e = makeEnemy(feet, cfg::BOSS_SPEED_FACTOR);
    e.box = {feet.x - cfg::BOSS_W / 2, feet.y - cfg::BOSS_H, cfg::BOSS_W, cfg::BOSS_H};
    e.isBoss = true;
    e.hp = cfg::BOSS_HP;
    e.damage = cfg::BOSS_DAMAGE;
    e.fireInterval = cfg::BOSS_FIRE_INTERVAL;
    e.visionRange = cfg::BOSS_VISION_RANGE;
    e.visionAngle = cfg::BOSS_VISION_ANGLE;
    e.facing = -1;   // mira hacia la entrada de su sala
    return e;
}

// Diferencia entre dos ángulos, normalizada a [-PI, PI]
static float angleDiff(float a, float b) {
    float d = std::fmod(a - b + 3 * PI, 2 * PI) - PI;
    return d;
}

// ¿El enemigo ve al jugador? Tiene que estar dentro del cono (alcance y apertura)
// y con línea de visión directa (sin bloques en medio).
static bool canSee(const Enemy& e, const Player& p, const Level& level) {
    float range = e.visionRange * (p.crouching ? cfg::CROUCH_VISION : 1.0f);
    float halfAngle = e.visionAngle * 0.5f * DEG2RAD;
    Vector2 eye = e.eye();
    // Probamos dos puntos del jugador: la cabeza y el centro
    Vector2 points[2] = {{p.box.x + p.box.width / 2, p.box.y + 6}, p.center()};
    for (Vector2 pt : points) {
        float dx = pt.x - eye.x, dy = pt.y - eye.y;
        float dist = std::hypot(dx, dy);
        if (dist > range) continue;
        if (std::fabs(angleDiff(std::atan2(dy, dx), e.lookAngle)) > halfAngle) continue;
        if (level.lineOfSight(eye, pt)) return true;
    }
    return false;
}

// ¿Puede seguir caminando hacia 'dir'? (no hay pared delante y hay suelo bajo el pie delantero)
static bool canWalk(const Enemy& e, const Level& level, int dir) {
    if (level.touchingWall(e.box, dir)) return false;
    float frontX = (dir > 0) ? e.box.x + e.box.width + 2 : e.box.x - 2;
    return level.groundAt({frontX, e.box.y + e.box.height});
}

static void startSearch(Enemy& e) {
    e.state = EnemyState::Search;
    e.searchTimer = cfg::SEARCH_TIME;
    e.searchTurnTimer = cfg::SEARCH_TURN;
}

static void investigate(Enemy& e, Vector2 pos) {
    if (e.state == EnemyState::Chase) return;   // si ya te ve, no hace falta
    e.state = EnemyState::Investigate;
    e.target = pos;
}

// Lógica de un solo enemigo (sin los avisos a los demás)
static void updateOne(Enemy& e, const Level& level, const Player& player, AlertInfo& alert, float dt) {
    float patrolSpeed = cfg::ENEMY_PATROL_SPEED * e.speedFactor;
    float chaseSpeed  = cfg::ENEMY_CHASE_SPEED  * e.speedFactor;
    e.vel.x = 0;

    switch (e.state) {
    case EnemyState::Patrol:
        if (e.glancing > 0) {                              // mirando por encima del hombro
            e.glancing -= dt;
            if (e.glancing <= 0) e.facing = -e.facing;     // vuelve a mirar al frente
        } else if (e.pauseTimer > 0) {
            e.pauseTimer -= dt;
            if (e.pauseTimer <= 0) e.facing = -e.facing;   // termina la pausa: darse la vuelta
        } else if (canWalk(e, level, e.facing)) {
            e.vel.x = e.facing * patrolSpeed;
            // De vez en cuando se para y mira hacia atrás
            e.glanceTimer -= dt;
            if (e.glanceTimer <= 0) {
                e.glancing = cfg::GLANCE_TIME;
                e.facing = -e.facing;
                e.glanceTimer = GetRandomValue((int)(cfg::GLANCE_MIN * 10), (int)(cfg::GLANCE_MAX * 10)) / 10.0f;
            }
        } else {
            e.pauseTimer = cfg::ENEMY_TURN_PAUSE;          // llegó a un borde: esperar un poco
        }
        break;

    case EnemyState::Chase: {
        // Te perdió de vista: ir a donde te vio por última vez.
        // (El jefe en alerta permanente no: sigue yendo hacia ti aunque no te vea.)
        if (!e.seesPlayer && !e.bossAlerted) {
            investigate(e, alert.lastKnown);
            break;
        }
        Vector2 pc = player.center(), ec = e.center();
        float dx = pc.x - ec.x, dy = pc.y - ec.y;
        e.facing = dx > 0 ? 1 : -1;
        bool inMelee = std::fabs(dx) < cfg::MELEE_RANGE && std::fabs(dy) < cfg::MELEE_RANGE;
        // Se acerca a ti mientras dispara; si te alcanza, golpea cuerpo a cuerpo
        if (!inMelee && canWalk(e, level, e.facing)) e.vel.x = e.facing * chaseSpeed;
        e.fireTimer  -= dt;
        e.meleeTimer -= dt;
        if (inMelee) {
            if (e.meleeTimer <= 0) { e.wantsMelee = true; e.meleeTimer = cfg::MELEE_INTERVAL; }
        } else if (e.fireTimer <= 0 && e.seesPlayer) {   // solo dispara si te ve
            e.wantsShoot = true;
            e.fireTimer = e.fireInterval;
        }
        break;
    }

    case EnemyState::Investigate: {
        float dx = e.target.x - e.center().x;
        int dir = dx > 0 ? 1 : -1;
        e.facing = dir;
        // Llegó, o no puede seguir (pared o borde): se pone a buscar
        if (std::fabs(dx) < 20 || !canWalk(e, level, dir)) startSearch(e);
        else e.vel.x = dir * chaseSpeed;
        break;
    }

    case EnemyState::Search:
        e.searchTimer -= dt;
        e.searchTurnTimer -= dt;
        if (e.searchTurnTimer <= 0) { e.facing = -e.facing; e.searchTurnTimer = cfg::SEARCH_TURN; }
        if (e.searchTimer <= 0) e.state = EnemyState::Patrol;
        break;
    }

    // Gravedad y colisiones (igual que el jugador)
    e.vel.y = std::fmin(e.vel.y + cfg::GRAVITY_DOWN * dt, cfg::MAX_FALL);
    level.moveBox(e.box, e.vel, dt);
    if (e.vel.x != 0) e.animTime += dt;

    // Hacia dónde apunta la linterna: al jugador si lo ve, si no al frente y algo hacia abajo
    float forward = (e.facing > 0) ? cfg::VISION_TILT * DEG2RAD : PI - cfg::VISION_TILT * DEG2RAD;
    if (e.state == EnemyState::Chase) {
        Vector2 eye = e.eye(), pc = player.center();
        float toPlayer = std::atan2(pc.y - eye.y, pc.x - eye.x);
        // Limitar a ±60° del frente para que no "gire la cabeza" de forma rara
        float d = angleDiff(toPlayer, forward);
        float lim = 60 * DEG2RAD;
        e.lookAngle = forward + (d > lim ? lim : (d < -lim ? -lim : d));
    } else {
        e.lookAngle = forward;
    }

    // Recalcular el cono recortado por las paredes (para dibujarlo y para la luz)
    e.cone.clear();
    float half = e.visionAngle * 0.5f * DEG2RAD;
    Vector2 eye = e.eye();
    for (int i = 0; i <= cfg::VISION_RAYS; i++) {
        float a = e.lookAngle - half + (2 * half) * i / cfg::VISION_RAYS;
        float d = level.castRay(eye, a, e.visionRange);
        e.cone.push_back({eye.x + std::cos(a) * d, eye.y + std::sin(a) * d});
    }
}

void updateEnemies(std::vector<Enemy>& enemies, const Level& level, const Player& player,
                   AlertInfo& alert, float dt) {
    bool anyoneSees = false;
    for (Enemy& e : enemies) {
        if (!e.alive) continue;
        e.wantsShoot = e.wantsMelee = e.justSpotted = false;
        if (e.hurtTimer > 0) e.hurtTimer -= dt;
        if (e.muzzleTimer > 0) e.muzzleTimer -= dt;
        e.seesPlayer = canSee(e, player, level);
        // Jefe en alerta permanente: te "ve" siempre que no haya un muro en medio
        if (e.isBoss && e.bossAlerted) e.seesPlayer = level.lineOfSight(e.eye(), player.center());
        if (e.seesPlayer) {
            if (e.state != EnemyState::Chase) {   // te acaba de ver: tarda un poco en reaccionar
                e.fireTimer  = cfg::ENEMY_REACTION;
                e.meleeTimer = cfg::ENEMY_REACTION;
                e.justSpotted = true;
            }
            e.state = EnemyState::Chase;
            if (e.isBoss) e.bossAlerted = true;
            anyoneSees = true;
        }
        if (e.bossAlerted) e.state = EnemyState::Chase;   // nunca vuelve a patrullar
    }

    // Si alguien te ve: se actualiza tu última posición y TODOS van hacia ella
    if (anyoneSees) {
        alert.lastKnown = player.center();
        for (Enemy& e : enemies)
            if (e.alive && !e.seesPlayer) investigate(e, alert.lastKnown);
    }

    alert.active = false;
    for (Enemy& e : enemies) {
        if (!e.alive) continue;
        updateOne(e, level, player, alert, dt);
        if (e.state != EnemyState::Patrol) alert.active = true;
    }
}

void makeNoise(std::vector<Enemy>& enemies, AlertInfo& alert, Vector2 pos, float radius) {
    bool heard = false;
    for (Enemy& e : enemies) {
        if (!e.alive) continue;
        float d = std::hypot(e.center().x - pos.x, e.center().y - pos.y);
        if (d <= radius) { investigate(e, pos); heard = true; }
    }
    if (heard) alert.lastKnown = pos;
}

Color coneColor(const Enemy& e) {
    switch (e.state) {
        case EnemyState::Chase:  return {255, 60, 50, 255};     // rojo: te ve
        case EnemyState::Patrol: return {255, 230, 140, 255};   // amarillo: patrulla
        default:                 return {255, 150, 40, 255};    // naranja: buscando
    }
}
