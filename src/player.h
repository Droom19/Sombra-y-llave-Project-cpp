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
    bool  shoot       = false; // click izquierdo mantenido
    bool  takedown    = false; // se pulsó E este frame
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

    // Combate
    int   hp = 0;
    float invulnTimer   = 0;   // > 0: no recibe daño (y parpadea)
    float shootCooldown = 0;   // > 0: todavía no puede volver a disparar
    float muzzleTimer   = 0;   // > 0: se dibuja el destello del cañón

    void reset(Vector2 feetPos);                       // colocar en el inicio del nivel (vida completa)
    void update(float dt, const Level& level, const PlayerInput& in);
    // Recibe daño desde la posición 'from'. Devuelve false si era invulnerable.
    bool takeDamage(int amount, Vector2 from);

    Vector2 center() const { return {box.x + box.width / 2, box.y + box.height / 2}; }
    // Hombro: a 40 px de los pies de pie y a 20 px agachado (coincide con el dibujo de art.cpp)
    Vector2 shoulder() const { return {box.x + box.width / 2, box.y + 18}; }
    Vector2 gunTip() const;                            // punta del arma (de ahí salen las balas)
    Vector2 feet()   const { return {box.x + box.width / 2, box.y + box.height}; }
};
