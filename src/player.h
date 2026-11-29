// player.h — el jugador: movimiento, salto, salto en pared, agacharse y apuntar.
#pragma once
#include "raylib.h"

class Level;

// Lo que el jugador "pide" este frame. Separarlo del teclado hace el código más fácil de probar.
struct PlayerInput {
    float move = 0;            // -1 izquierda, 0 nada, +1 derecha
    bool  jumpPressed = false; // se pulsó saltar este frame
    bool  jumpHeld    = false; // se mantiene saltar
    bool  crouch      = false;
    Vector2 mouseWorld{0, 0};  // posición del mouse en el mundo
};
PlayerInput readPlayerInput(Camera2D cam);  // lee teclado y mouse

struct Player {
    Rectangle box{};       // caja de colisión (x,y = esquina superior izquierda)
    Vector2   vel{0, 0};   // velocidad en px/s
    bool  onGround  = false;
    bool  crouching = false;
    int   facing    = 1;   // 1 = mira a la derecha, -1 = izquierda
    int   wallDir   = 0;   // pared pegada mientras está en el aire (-1/0/+1)
    float aimAngle  = 0;   // ángulo del brazo hacia el mouse (radianes)
    float animTime  = 0;   // reloj para la animación de caminar

    float coyoteTimer = 0, jumpBufferTimer = 0, wallLockTimer = 0;

    void reset(Vector2 feetPos);                       // colocar en el inicio del nivel
    void update(float dt, const Level& level, const PlayerInput& in);

    Vector2 center() const { return {box.x + box.width / 2, box.y + box.height / 2}; }
    Vector2 feet()   const { return {box.x + box.width / 2, box.y + box.height}; }
};
