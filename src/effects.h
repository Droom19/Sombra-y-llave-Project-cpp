// effects.h — efectos visuales: chispas, partículas, números de daño y temblor de cámara.
#pragma once
#include <string>
#include <vector>
#include "raylib.h"

struct Particle {
    Vector2 pos{0, 0}, vel{0, 0};
    float life = 0, maxLife = 1;   // segundos que le quedan / que dura en total
    float size = 2;
    float gravity = 0;             // px/s² hacia abajo
    Color color = WHITE;
};

struct FloatText {
    Vector2 pos{0, 0};
    std::string text;
    Color color = WHITE;
    float life = 0;
};

class Effects {
public:
    void clear();
    void update(float dt);

    void sparks(Vector2 pos, int count, Color color);        // chispas (bala contra metal)
    void burst(Vector2 pos, Color armor);                    // al eliminar a un enemigo
    void text(Vector2 pos, const std::string& t, Color c);   // número flotante ("-3")
    void shake(float power);                                 // temblor de cámara (px)

    Vector2 shakeOffset() const;   // desplazamiento de cámara de este frame
    void draw() const;             // dibuja en coordenadas del mundo

private:
    std::vector<Particle>  particles;
    std::vector<FloatText> texts;
    float shakePower = 0;
};
