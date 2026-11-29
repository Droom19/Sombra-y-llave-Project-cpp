// player.cpp — física y controles del jugador.
#include "player.h"
#include <cmath>
#include "config.h"
#include "level.h"

// Acerca 'value' a 'target' como máximo 'maxDelta' (sirve para acelerar/frenar suave)
static float approach(float value, float target, float maxDelta) {
    if (value < target) return std::fmin(value + maxDelta, target);
    return std::fmax(value - maxDelta, target);
}

void Player::reset(Vector2 feetPos) {
    box = {feetPos.x - cfg::PLAYER_W / 2, feetPos.y - cfg::PLAYER_H, cfg::PLAYER_W, cfg::PLAYER_H};
    vel = {0, 0};
    onGround = crouching = false;
    facing = 1; wallDir = 0;
    coyoteTimer = jumpBufferTimer = wallLockTimer = 0;
    hp = cfg::PLAYER_MAX_HP;
    invulnTimer = shootCooldown = muzzleTimer = 0;
}

bool Player::takeDamage(int amount, Vector2 from) {
    if (invulnTimer > 0 || hp <= 0) return false;
    hp -= amount;
    if (hp < 0) hp = 0;
    invulnTimer = cfg::PLAYER_INVULN_TIME;
    // Empujón hacia el lado contrario al golpe
    int dir = (center().x >= from.x) ? 1 : -1;
    vel.x = dir * cfg::KNOCKBACK_X;
    vel.y = -cfg::KNOCKBACK_Y;
    wallLockTimer = 0.15f;   // durante un instante el empujón manda sobre el teclado
    return true;
}

Vector2 Player::gunTip() const {
    Vector2 s = shoulder();
    return {s.x + std::cos(aimAngle) * 32, s.y + std::sin(aimAngle) * 32};
}

PlayerInput readPlayerInput(Camera2D cam) {
    PlayerInput in;
    if (IsKeyDown(KEY_D)) in.move += 1;
    if (IsKeyDown(KEY_A)) in.move -= 1;
    in.jumpPressed = IsKeyPressed(KEY_W) || IsKeyPressed(KEY_SPACE);
    in.jumpHeld    = IsKeyDown(KEY_W)    || IsKeyDown(KEY_SPACE);
    in.crouch      = IsKeyDown(KEY_S);
    in.shoot       = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    in.takedown    = IsKeyPressed(KEY_E);
    in.mouseWorld  = GetScreenToWorld2D(GetMousePosition(), cam);
    return in;
}

void Player::update(float dt, const Level& level, const PlayerInput& in) {
    const float input = in.move;
    const bool jumpPressed = in.jumpPressed, jumpHeld = in.jumpHeld, crouchHeld = in.crouch;
    const Vector2 mouseWorld = in.mouseWorld;

    // --- Agacharse / levantarse --------------------------------------------
    // Al agacharse la caja se hace más baja, manteniendo los pies en el mismo sitio.
    const float dh = cfg::PLAYER_H - cfg::PLAYER_CROUCH_H;
    if (crouchHeld && onGround && !crouching) {
        crouching = true;
        box.y += dh; box.height = cfg::PLAYER_CROUCH_H;
    } else if ((!crouchHeld || !onGround || jumpPressed) && crouching) {
        // Solo se levanta si hay espacio arriba (por ejemplo, no bajo un techo bajo)
        Rectangle standing = {box.x, box.y - dh, box.width, cfg::PLAYER_H};
        if (!level.overlapsSolid(standing)) { crouching = false; box = standing; }
    }

    // --- Movimiento horizontal con aceleración suave ------------------------
    float maxSpeed = crouching ? cfg::CROUCH_SPEED : cfg::WALK_SPEED;
    float accel    = cfg::WALK_SPEED / cfg::ACCEL_TIME;   // px/s²
    if (wallLockTimer > 0) {
        wallLockTimer -= dt;   // justo tras saltar en pared, el empuje manda
    } else {
        vel.x = approach(vel.x, input * maxSpeed, accel * dt);
    }

    // --- Salto ---------------------------------------------------------------
    if (jumpPressed) jumpBufferTimer = cfg::JUMP_BUFFER;
    coyoteTimer = onGround ? cfg::COYOTE_TIME : coyoteTimer - dt;

    // Velocidad inicial necesaria para llegar a JUMP_HEIGHT: v = sqrt(2·g·h)
    const float jumpSpeed = std::sqrt(2.0f * cfg::GRAVITY_UP * cfg::JUMP_HEIGHT);

    // ¿Pegado a una pared en el aire?
    wallDir = 0;
    if (!onGround) {
        if (level.touchingWall(box, 1))  wallDir = 1;
        if (level.touchingWall(box, -1)) wallDir = -1;
    }

    if (jumpBufferTimer > 0 && !crouching) {
        if (coyoteTimer > 0) {                 // salto normal
            vel.y = -jumpSpeed;
            jumpBufferTimer = coyoteTimer = 0;
        } else if (wallDir != 0) {             // salto en pared: impulso hacia el lado contrario
            vel.y = -jumpSpeed * 0.92f;
            vel.x = -wallDir * cfg::WALL_JUMP_PUSH;
            wallLockTimer = cfg::WALL_JUMP_LOCK;
            jumpBufferTimer = 0;
        }
    }
    jumpBufferTimer -= dt;

    // --- Gravedad --------------------------------------------------------------
    // Subiendo usa GRAVITY_UP; si sueltas el salto antes, sube menos (gravedad x2.2).
    // Bajando usa GRAVITY_DOWN, que es más fuerte: la caída se siente con peso.
    float g;
    if (vel.y < 0) g = jumpHeld ? cfg::GRAVITY_UP : cfg::GRAVITY_UP * 2.2f;
    else           g = cfg::GRAVITY_DOWN;
    vel.y += g * dt;
    if (vel.y > cfg::MAX_FALL) vel.y = cfg::MAX_FALL;

    // Deslizarse por la pared si empujas hacia ella
    if (wallDir != 0 && input == (float)wallDir && vel.y > cfg::WALL_SLIDE_SPEED)
        vel.y = cfg::WALL_SLIDE_SPEED;

    // --- Mover y chocar con el mapa ----------------------------------------------
    MoveResult r = level.moveBox(box, vel, dt);
    onGround = r.onGround;

    // --- Apuntar: el personaje mira hacia el mouse ---------------------------------
    Vector2 sh = shoulder();
    aimAngle = std::atan2(mouseWorld.y - sh.y, mouseWorld.x - sh.x);
    facing = (mouseWorld.x >= sh.x) ? 1 : -1;

    if (onGround && std::fabs(vel.x) > 5) animTime += dt;

    // Temporizadores de combate
    if (invulnTimer > 0)   invulnTimer -= dt;
    if (shootCooldown > 0) shootCooldown -= dt;
    if (muzzleTimer > 0)   muzzleTimer -= dt;
}
