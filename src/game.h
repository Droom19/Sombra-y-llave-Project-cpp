// game.h — el estado completo de una partida (lo usan main.cpp y hud.cpp).
#pragma once
#include <string>
#include <vector>
#include "raylib.h"
#include "combat.h"
#include "effects.h"
#include "enemy.h"
#include "level.h"
#include "lighting.h"
#include "player.h"

// La llave: la lleva un enemigo, puede estar tirada en el mapa (cae con gravedad) o en tus manos
struct Key {
    Rectangle box{0, 0, 20, 20};
    Vector2   vel{0, 0};
    bool onMap   = false;   // visible en el mundo
    bool carried = false;   // la tiene el jugador
};

// Pantallas del juego
enum class Screen { Title, Playing, Dead, LevelComplete, Victory };

struct Game {
    Screen screen = Screen::Title;
    int    levelIndex = 0;
    Level  level;
    Player player;
    Key    key;
    std::vector<Enemy>  enemies;
    std::vector<Bullet> bullets;
    AlertInfo alert;
    Lighting  lighting;
    Effects   fx;
    Camera2D camera{};          // cámara que sigue al jugador
    Camera2D renderCam{};       // la misma + temblor (es la que se usa para dibujar)
    float  levelTime = 0;       // segundos jugados en este nivel
    int    takedownTarget = -1; // enemigo que puedes abatir ahora con E (-1 = ninguno)
    std::string message;        // aviso temporal en pantalla
    float  messageTimer = 0;
    bool   tutorialDone[6] = {}; // pasos completados del tutorial (nivel 1)
};
