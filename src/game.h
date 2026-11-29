// game.h — the full state of a play session (used by main.cpp and hud.cpp).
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

// The key: an enemy carries it; it can lie on the map (falling with gravity) or be in your hands
struct Key {
    Rectangle box{0, 0, 20, 20};
    Vector2   vel{0, 0};
    bool onMap   = false;   // visible in the world
    bool carried = false;   // the player has it
};

// Game screens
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
    Camera2D camera{};          // camera that follows the player
    Camera2D renderCam{};       // the same one + shake (this is the one used for drawing)
    float  levelTime = 0;       // seconds played in this level
    int    takedownTarget = -1; // enemy you can take down with E right now (-1 = none)
    std::string message;        // temporary on-screen message
    float  messageTimer = 0;
    bool   tutorialDone[6] = {}; // completed tutorial steps (level 1)
};
