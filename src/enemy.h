// enemy.h — enemies: patrolling, flashlight (vision) and alert states.
#pragma once
#include <cmath>
#include <vector>
#include "raylib.h"
#include "config.h"

class Level;
struct Player;

// Enemy states (state machine)
enum class EnemyState {
    Patrol,       // walks back and forth               -> yellow cone
    Chase,        // can see you                         -> red cone
    Investigate,  // goes to your last known position    -> orange cone
    Search,       // looks both ways for a few seconds   -> orange cone
};

struct Enemy {
    Rectangle  box{};
    Vector2    vel{0, 0};
    int        facing = 1;                 // 1 right, -1 left
    EnemyState state  = EnemyState::Patrol;
    bool  alive  = true;
    bool  isBoss  = false;
    bool  isHeavy = false;                 // "Heavy": more health and a 3-pellet shotgun
    bool  hasKey  = false;

    float speedFactor = 1.0f;              // < 1 for the slow tutorial enemy
    float visionRange = 0, visionAngle = 0; // range (px) and full aperture (degrees)
    float lookAngle   = 0;                 // where the flashlight points (radians)

    float pauseTimer = 0;                  // pause when turning around while patrolling
    float glanceTimer = 0;                 // countdown until it looks back
    float glancing = 0;                    // > 0: it is looking back
    float searchTimer = 0, searchTurnTimer = 0;
    Vector2 target{0, 0};                  // position to investigate
    bool  seesPlayer = false;
    float animTime = 0;

    // Combat: the enemy "asks" to attack and main.cpp creates the bullet or applies the hit
    int   damage = 2;                      // damage per hit
    float fireInterval = 1.2f;             // seconds between shots
    float fireTimer = 0, meleeTimer = 0;
    bool  wantsShoot = false, wantsMelee = false;
    bool  justSpotted = false;             // spotted you this frame (for the alert sound)
    float muzzleTimer = 0;                 // > 0: the muzzle flash is drawn

    // Health and boss
    int   hp = cfg::ENEMY_HP;              // each of your shots removes PLAYER_SHOT_DAMAGE
    bool  bossAlerted = false;             // once the boss spots you, it never forgets you
    float hurtTimer = 0;                   // flash when hit by a shot

    std::vector<Vector2> cone;             // cone points, already clipped by walls

    // Positions proportional to size (so they also work for the boss, which is 1.5x bigger)
    float   scale()  const { return box.height / cfg::ENEMY_H; }
    // (they match the drawing in art.cpp: visor 50 px above the feet, shoulder 40 px)
    Vector2 eye()      const { return {box.x + box.width / 2 + facing * 6 * scale(), box.y + 9 * scale()}; }
    Vector2 center()   const { return {box.x + box.width / 2, box.y + box.height / 2}; }
    Vector2 shoulder() const { return {box.x + box.width / 2, box.y + 18 * scale()}; }
    Vector2 gunPos()   const {   // gun tip, pointing where the flashlight points
        Vector2 s = shoulder();
        return {s.x + std::cos(lookAngle) * 30 * scale(), s.y + std::sin(lookAngle) * 30 * scale()};
    }
};

// Information shared by all enemies about where you are
struct AlertInfo {
    bool    active = false;        // is anyone chasing or searching?
    Vector2 lastKnown{0, 0};       // player's last known position (marked in the world)
};

Enemy makeEnemy(Vector2 feet, float speedFactor);
Enemy makeHeavy(Vector2 feet);
Enemy makeBoss(Vector2 feet);

// Updates every enemy. If one of them sees you, it warns the others.
void updateEnemies(std::vector<Enemy>& enemies, const Level& level, const Player& player,
                   AlertInfo& alert, float dt);

// A noise (for example, your gunshot) makes nearby enemies go and investigate.
void makeNoise(std::vector<Enemy>& enemies, AlertInfo& alert, Vector2 pos, float radius);

// Cone color depending on the state
Color coneColor(const Enemy& e);
