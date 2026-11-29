// enemy.h — enemigos: patrulla, linterna (visión) y estados de alerta.
#pragma once
#include <cmath>
#include <vector>
#include "raylib.h"
#include "config.h"

class Level;
struct Player;

// Estados de un enemigo (máquina de estados)
enum class EnemyState {
    Patrol,       // camina de un lado a otro            -> cono amarillo
    Chase,        // te está viendo                      -> cono rojo
    Investigate,  // va a tu última posición conocida    -> cono naranja
    Search,       // mira a ambos lados unos segundos    -> cono naranja
};

struct Enemy {
    Rectangle  box{};
    Vector2    vel{0, 0};
    int        facing = 1;                 // 1 derecha, -1 izquierda
    EnemyState state  = EnemyState::Patrol;
    bool  alive  = true;
    bool  isBoss  = false;
    bool  isHeavy = false;                 // "Pesado": más vida y escopeta de 3 balas
    bool  hasKey  = false;

    float speedFactor = 1.0f;              // < 1 para el enemigo lento del tutorial
    float visionRange = 0, visionAngle = 0; // alcance (px) y apertura total (grados)
    float lookAngle   = 0;                 // hacia dónde apunta la linterna (radianes)

    float pauseTimer = 0;                  // pausa al girarse patrullando
    float glanceTimer = 0;                 // cuenta atrás para mirar hacia atrás
    float glancing = 0;                    // > 0: está mirando hacia atrás
    float searchTimer = 0, searchTurnTimer = 0;
    Vector2 target{0, 0};                  // posición a investigar
    bool  seesPlayer = false;
    float animTime = 0;

    // Combate: el enemigo "pide" atacar y main.cpp crea la bala o aplica el golpe
    int   damage = 2;                      // daño por golpe (dpg)
    float fireInterval = 1.2f;             // segundos entre disparos
    float fireTimer = 0, meleeTimer = 0;
    bool  wantsShoot = false, wantsMelee = false;
    bool  justSpotted = false;             // te acaba de ver este frame (para el sonido de alerta)
    float muzzleTimer = 0;                 // > 0: se dibuja el destello del cañón

    // Jefe
    int   hp = cfg::ENEMY_HP;              // cada disparo tuyo quita PLAYER_SHOT_DAMAGE
    bool  bossAlerted = false;             // el jefe, una vez te detecta, no te olvida
    float hurtTimer = 0;                   // parpadeo al recibir un disparo

    std::vector<Vector2> cone;             // puntos del cono ya recortado por las paredes

    // Posiciones proporcionales al tamaño (así sirven para el jefe, que es 1.5x más grande)
    float   scale()  const { return box.height / cfg::ENEMY_H; }
    // (coinciden con el dibujo de art.cpp: visor a 50 px de los pies, hombro a 40 px)
    Vector2 eye()      const { return {box.x + box.width / 2 + facing * 6 * scale(), box.y + 9 * scale()}; }
    Vector2 center()   const { return {box.x + box.width / 2, box.y + box.height / 2}; }
    Vector2 shoulder() const { return {box.x + box.width / 2, box.y + 18 * scale()}; }
    Vector2 gunPos()   const {   // punta del arma, que apunta hacia donde mira la linterna
        Vector2 s = shoulder();
        return {s.x + std::cos(lookAngle) * 30 * scale(), s.y + std::sin(lookAngle) * 30 * scale()};
    }
};

// Información compartida por todos los enemigos sobre dónde estás
struct AlertInfo {
    bool    active = false;        // ¿hay alguien persiguiendo o buscando?
    Vector2 lastKnown{0, 0};       // última posición conocida del jugador (se marca en el mundo)
};

Enemy makeEnemy(Vector2 feet, float speedFactor);
Enemy makeHeavy(Vector2 feet);
Enemy makeBoss(Vector2 feet);

// Actualiza todos los enemigos. Si alguno te ve, avisa a los demás.
void updateEnemies(std::vector<Enemy>& enemies, const Level& level, const Player& player,
                   AlertInfo& alert, float dt);

// Un ruido (por ejemplo, tu disparo) hace que los enemigos cercanos vayan a investigar.
void makeNoise(std::vector<Enemy>& enemies, AlertInfo& alert, Vector2 pos, float radius);

// Color del cono según el estado
Color coneColor(const Enemy& e);
