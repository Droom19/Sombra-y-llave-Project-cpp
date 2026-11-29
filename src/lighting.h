// lighting.h — oscuridad del escenario y luces que la "recortan".
//
// Cómo funciona:
//   1) Pintamos una capa negra casi opaca en una textura del tamaño de la pantalla.
//   2) Dibujamos las luces encima con un modo de mezcla especial que RESTA opacidad:
//      donde hay luz, la capa negra se vuelve transparente.
//   3) Dibujamos esa textura encima del juego.
#pragma once
#include <vector>
#include "raylib.h"

class Lighting {
public:
    void init(int width, int height);
    void unload();

    // Entre begin() y end() se dibujan las luces, en coordenadas del mundo
    void begin(const Camera2D& cam, float darkness);
    void end();

    // Luz redonda que se desvanece hacia el borde. 'strength' 0..1
    void circle(Vector2 center, float radius, float strength);
    // Luz en forma de cono: 'origin' y los puntos del borde ya recortados por las paredes
    void cone(Vector2 origin, const std::vector<Vector2>& points, float range, float strength);

    void draw() const;   // dibuja la capa de oscuridad sobre la pantalla

private:
    RenderTexture2D target{};
};

// Dibuja un cono con color que se desvanece con la distancia (se usa para teñir las linternas)
void drawConeGradient(Vector2 origin, const std::vector<Vector2>& points, float range, Color color);
