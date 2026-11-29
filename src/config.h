// config.h — tunable game constants.
// Change these numbers to "tune" how the game feels without touching the logic.
#pragma once

namespace cfg {

// --- Window ---------------------------------------------------------------
constexpr int   SCREEN_W = 1280;
constexpr int   SCREEN_H = 720;

// --- World ----------------------------------------------------------------
constexpr float TILE = 48.0f;            // size of each grid tile (px)

// --- Player: movement -----------------------------------------------------
constexpr float WALK_SPEED   = 440.0f;   // px/s walking (140 and 220 felt too slow)
constexpr float CROUCH_SPEED = 220.0f;   // px/s crouched (half of walking)
constexpr float ACCEL_TIME   = 0.15f;    // seconds to reach top speed (and to stop)
constexpr float JUMP_HEIGHT  = 168.0f;   // maximum jump height (3.5 tiles)
constexpr float GRAVITY_UP   = 1400.0f;  // gravity while rising (px/s²)
constexpr float GRAVITY_DOWN = 2200.0f;  // gravity while falling (stronger = feels heavier)
constexpr float MAX_FALL     = 900.0f;   // maximum fall speed
constexpr float WALL_SLIDE_SPEED = 110.0f; // maximum speed while sliding down a wall
constexpr float WALL_JUMP_PUSH   = 380.0f; // horizontal push of a wall jump (matches WALK_SPEED)
constexpr float WALL_JUMP_LOCK   = 0.18f;  // time during which the push overrides the keyboard
constexpr float COYOTE_TIME  = 0.08f;    // grace time to jump right after walking off a ledge
constexpr float JUMP_BUFFER  = 0.10f;    // grace time if you press jump slightly before landing

// Player collision box size
constexpr float PLAYER_W        = 26.0f;
constexpr float PLAYER_H        = 58.0f;
constexpr float PLAYER_CROUCH_H = 38.0f;

// --- Enemies ----------------------------------------------------------------
constexpr float ENEMY_W = 28.0f;
constexpr float ENEMY_H = 58.0f;
constexpr float ENEMY_PATROL_SPEED = 90.0f;   // px/s while patrolling
constexpr float ENEMY_CHASE_SPEED  = 190.0f;  // px/s going to your last position
constexpr float ENEMY_SLOW_FACTOR  = 0.6f;    // the level 1 (tutorial) enemy is slower
constexpr float ENEMY_TURN_PAUSE   = 0.8f;    // pause at an edge before turning around
constexpr float SEARCH_TIME     = 5.0f;       // seconds searching before going back to patrol
constexpr float SEARCH_TURN     = 1.2f;       // how often it looks the other way while searching

// Extra guard perception
constexpr float HEARING_RADIUS  = 230.0f;     // they hear your steps if you walk upright this close
constexpr float FOOTSTEP_SPEED  = 150.0f;     // above this speed (and standing) your steps make noise
constexpr float GLANCE_MIN      = 3.0f;       // while patrolling they look back every 3-6 s...
constexpr float GLANCE_MAX      = 6.0f;
constexpr float GLANCE_TIME     = 0.7f;       // ...for this long

// --- Combat ---------------------------------------------------------------
constexpr int   PLAYER_MAX_HP       = 15;     // player health (full at the start of each level)
constexpr float PLAYER_INVULN_TIME  = 0.5f;   // invulnerability after taking damage
constexpr float KNOCKBACK_X         = 300.0f; // knockback when hit
constexpr float KNOCKBACK_Y         = 220.0f;
constexpr float PLAYER_FIRE_COOLDOWN = 0.25f; // minimum time between your shots
constexpr float PLAYER_BULLET_SPEED = 1400.0f;
constexpr int   PLAYER_SHOT_DAMAGE  = 4;      // damage of each of your shots
constexpr float NOISE_RADIUS        = 650.0f; // your gunshots can be heard up to this distance
constexpr float TAKEDOWN_RANGE      = 64.0f;  // distance for an E takedown

constexpr int   ENEMY_HP            = 4;      // normal guard: dies from 1 shot
constexpr float ENEMY_BULLET_SPEED  = 800.0f;
constexpr float ENEMY_AIM_SPREAD    = 4.0f;   // aim inaccuracy (degrees)
constexpr float ENEMY_AIM_LEAD      = 0.7f;   // how much they lead your movement when aiming (0 = none)
constexpr float ENEMY_REACTION      = 0.25f;  // delay before their first shot after spotting you
constexpr float MELEE_RANGE         = 52.0f;  // at this distance they hit you in melee
constexpr float MELEE_INTERVAL      = 0.8f;   // seconds between melee hits

// Per level (index 0 = level 1 ... 4 = level 5)
constexpr int   ENEMY_DAMAGE[5]        = {2, 2, 3, 3, 3};                  // damage per hit
constexpr float ENEMY_FIRE_INTERVAL[5] = {1.2f, 1.05f, 0.9f, 0.75f, 0.6f}; // seconds between shots

// --- Heavy: between the guard and the boss, with a shotgun -------------------
constexpr float HEAVY_SCALE        = 1.2f;   // 1.2 times bigger than a guard
constexpr int   HEAVY_HP           = 12;     // 3 shots
constexpr float HEAVY_SPEED_FACTOR = 0.8f;
constexpr float HEAVY_FIRE_INTERVAL = 1.6f;  // seconds between shotgun blasts
constexpr float SHOTGUN_SPREAD     = 12.0f;  // angle between the 3 pellets (up, center, down)
constexpr float SHOTGUN_RANGE      = 380.0f; // range of shotgun pellets (px)

// --- Boss (level 5) ----------------------------------------------------------
constexpr const char* BOSS_NAME   = "COMMANDER KRAG";
constexpr float BOSS_W            = ENEMY_W * 1.5f;   // 1.5 times bigger
constexpr float BOSS_H            = ENEMY_H * 1.5f;
constexpr int   BOSS_HP           = 20;     // 5 shots
constexpr int   BOSS_DAMAGE       = 5;      // damage per shot or melee hit
constexpr float BOSS_FIRE_INTERVAL = 1.0f;  // seconds between its shots
constexpr float BOSS_SPEED_FACTOR = 0.8f;   // heavy armor: a bit slower
constexpr float BOSS_VISION_RANGE = 380.0f; // longer flashlight...
constexpr float BOSS_VISION_ANGLE = 70.0f;  // ...and wider

// --- Vision (flashlight) ---------------------------------------------------
constexpr float VISION_RANGE    = 260.0f;     // cone range (px)
constexpr float VISION_ANGLE    = 48.0f;      // full cone aperture (degrees)
constexpr float VISION_TILT     = 10.0f;      // the flashlight points slightly down (degrees)
constexpr float CROUCH_VISION   = 0.6f;       // crouched, they only see you at 60 % of the range
constexpr int   VISION_RAYS     = 32;         // rays used to draw the cone

// --- Lighting ---------------------------------------------------------------
constexpr float DARKNESS        = 0.85f;      // 0 = no darkness, 1 = fully opaque
constexpr unsigned char DARKNESS_RGB[3] = {4, 12, 14};  // color of the gloom (very dark teal)
constexpr float PLAYER_LIGHT_RADIUS = 115.0f; // player's light halo
constexpr float LAMP_LIGHT_RADIUS   = 150.0f; // emergency lamps

// --- Camera ---------------------------------------------------------------
constexpr float CAMERA_LERP = 6.0f;      // higher = the camera follows faster
constexpr float CAMERA_BOTTOM_MARGIN = 110.0f; // extra space below the level so the HUD doesn't cover the player

} // namespace cfg
