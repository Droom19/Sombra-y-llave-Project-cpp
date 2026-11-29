// art.h — all of the game's art, drawn with raylib shapes (no images).
#pragma once
#include "raylib.h"

class Level;

// Colors and shape of each kind of soldier
struct SoldierStyle {
    Color armor;       // main armor color
    Color armorDark;   // shadows and dark parts
    Color visor;       // helmet visor (glows)
    Color trim;        // details (gold on the boss)
    bool  bulky;       // bigger shoulder pads (Heavy and boss)
    float gunLength;   // gun length
};

SoldierStyle playerStyle();
SoldierStyle guardStyle();
SoldierStyle heavyStyle();
SoldierStyle bossStyle();

// Draws a soldier with its feet at 'feet'. 'aimAngle' is where the gun points (radians).
void drawSoldier(const SoldierStyle& st, Vector2 feet, float scale, int facing, float aimAngle,
                 float walkTime, bool crouching, bool inAir, bool flash);

// Layered parallax background (screen coordinates; call it before BeginMode2D)
void drawBackground(const Camera2D& cam);
// Decoration behind the tiles: girders, pipes, cables, turrets and lamps
void drawLevelDecor(const Level& level, Rectangle view, float time);
// Level tiles: metal with hazard stripes, boxes and bridges
void drawLevelTiles(const Level& level, Rectangle view);

void drawDoor(Rectangle door, bool unlocked, float time);
void drawKeyShape(Vector2 center, float scale, Color color);
void drawGunIcon(Rectangle area, Color color);
void drawCrosshair(Vector2 screenPos);

// World rectangle visible on screen (so we don't draw what is off-screen)
Rectangle cameraView(const Camera2D& cam);
