// art.h — todo el arte del juego, dibujado con figuras de raylib (sin imágenes).
#pragma once
#include "raylib.h"

class Level;

// Colores y forma de cada tipo de soldado
struct SoldierStyle {
    Color armor;       // color principal de la armadura
    Color armorDark;   // sombras y piezas oscuras
    Color visor;       // visor del casco (brilla)
    Color trim;        // detalles (dorado en el jefe)
    bool  bulky;       // hombreras más grandes (Pesado y jefe)
    float gunLength;   // largo del arma
};

SoldierStyle playerStyle();
SoldierStyle guardStyle();
SoldierStyle heavyStyle();
SoldierStyle bossStyle();

// Dibuja un soldado con los pies en 'feet'. 'aimAngle' es hacia dónde apunta el arma (radianes).
void drawSoldier(const SoldierStyle& st, Vector2 feet, float scale, int facing, float aimAngle,
                 float walkTime, bool crouching, bool inAir, bool flash);

// Fondo en capas con parallax (en coordenadas de pantalla; se llama antes de BeginMode2D)
void drawBackground(const Camera2D& cam);
// Decoración detrás de los bloques: vigas, tuberías, cables, torretas y lámparas
void drawLevelDecor(const Level& level, Rectangle view, float time);
// Bloques del nivel: metal con franjas de peligro, cajas y puentes
void drawLevelTiles(const Level& level, Rectangle view);

void drawDoor(Rectangle door, bool unlocked, float time);
void drawKeyShape(Vector2 center, float scale, Color color);
void drawGunIcon(Rectangle area, Color color);
void drawCrosshair(Vector2 screenPos);

// Rectángulo del mundo que se ve en pantalla (para no dibujar lo que está fuera)
Rectangle cameraView(const Camera2D& cam);
