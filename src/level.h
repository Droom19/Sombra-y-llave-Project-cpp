// level.h — el nivel: cuadrícula de bloques, colisiones y (más adelante) raycast.
#pragma once
#include <string>
#include <vector>
#include "raylib.h"

// Resultado de mover una caja contra el mapa
struct MoveResult {
    bool onGround   = false;  // tocó suelo (cayendo)
    bool hitCeiling = false;  // chocó con el techo (subiendo)
    int  wall       = 0;      // -1 chocó a la izquierda, +1 a la derecha, 0 nada
};

class Level {
public:
    // Carga el mapa desde un array de strings (un carácter = un bloque)
    void load(const std::vector<std::string>& map);

    int   width()  const { return w; }   // en bloques
    int   height() const { return h; }
    float pixelWidth()  const;
    float pixelHeight() const;

    char tileAt(int tx, int ty) const;   // fuera del mapa devuelve '#'
    bool isSolid(int tx, int ty) const;      // bloque macizo (no se atraviesa)
    bool isPlatform(int tx, int ty) const;   // plataforma: se atraviesa desde abajo

    // Mueve la caja 'box' con velocidad 'vel' durante 'dt' y la saca de los bloques.
    MoveResult moveBox(Rectangle& box, Vector2& vel, float dt) const;
    // ¿Hay pared justo pegada a la caja en esa dirección (-1 izq, +1 der)?
    bool touchingWall(const Rectangle& box, int dir) const;
    // ¿La caja choca con algún bloque macizo?
    bool overlapsSolid(const Rectangle& box) const;

    Vector2 playerStart{0, 0};

    void draw() const;  // dibujo simple de los bloques

private:
    std::vector<std::string> rows;
    int w = 0, h = 0;
};
