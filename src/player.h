// player.h — the player: movement, jumping, wall jumping, crouching and aiming.
#pragma once
#include "raylib.h"

class Level;

// What the player "asks for" this frame. Keeping it apart from the keyboard makes the code easier to test.
struct PlayerInput {
    float move = 0;            // -1 left, 0 nothing, +1 right
    bool  jumpPressed = false; // jump was pressed this frame
    bool  jumpHeld    = false; // jump is being held
    bool  crouch      = false;
    bool  shoot       = false; // left click held
    bool  takedown    = false; // E was pressed this frame
    Vector2 mouseWorld{0, 0};  // mouse position in the world
};
PlayerInput readPlayerInput(Camera2D cam);  // reads keyboard and mouse

struct Player {
    Rectangle box{};       // collision box (x,y = top-left corner)
    Vector2   vel{0, 0};   // velocity in px/s
    bool  onGround  = false;
    bool  crouching = false;
    int   facing    = 1;   // 1 = facing right, -1 = left
    int   wallDir   = 0;   // wall touched while in the air (-1/0/+1)
    float aimAngle  = 0;   // arm angle towards the mouse (radians)
    float animTime  = 0;   // clock for the walking animation

    float coyoteTimer = 0, jumpBufferTimer = 0, wallLockTimer = 0;

    // Combat
    int   hp = 0;
    float invulnTimer   = 0;   // > 0: takes no damage (and blinks)
    float shootCooldown = 0;   // > 0: can't shoot again yet
    float muzzleTimer   = 0;   // > 0: the muzzle flash is drawn

    void reset(Vector2 feetPos);                       // place at the level start (full health)
    void update(float dt, const Level& level, const PlayerInput& in);
    // Takes damage coming from position 'from'. Returns false if it was invulnerable.
    bool takeDamage(int amount, Vector2 from);

    Vector2 center() const { return {box.x + box.width / 2, box.y + box.height / 2}; }
    // Shoulder: 40 px above the feet standing and 20 px crouched (matches the drawing in art.cpp)
    Vector2 shoulder() const { return {box.x + box.width / 2, box.y + 18}; }
    Vector2 gunTip() const;                            // tip of the gun (bullets come out of here)
    Vector2 feet()   const { return {box.x + box.width / 2, box.y + box.height}; }
};
