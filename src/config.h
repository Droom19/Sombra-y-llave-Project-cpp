// config.h — constantes ajustables del juego.
// Cambia estos números para "afinar" cómo se siente el juego sin tocar la lógica.
#pragma once

namespace cfg {

// --- Ventana --------------------------------------------------------------
constexpr int   SCREEN_W = 1280;
constexpr int   SCREEN_H = 720;

// --- Mundo ----------------------------------------------------------------
constexpr float TILE = 48.0f;            // tamaño de cada bloque de la cuadrícula (px)

// --- Jugador: movimiento --------------------------------------------------
constexpr float WALK_SPEED   = 440.0f;   // px/s caminando (140 y 220 se sentían demasiado lentos)
constexpr float CROUCH_SPEED = 220.0f;   // px/s agachado (la mitad de caminar)
constexpr float ACCEL_TIME   = 0.15f;    // segundos para llegar a la velocidad máxima (y para frenar)
constexpr float JUMP_HEIGHT  = 168.0f;   // altura máxima del salto (3.5 bloques)
constexpr float GRAVITY_UP   = 1400.0f;  // gravedad mientras sube (px/s²)
constexpr float GRAVITY_DOWN = 2200.0f;  // gravedad al caer (más fuerte = sensación de peso)
constexpr float MAX_FALL     = 900.0f;   // velocidad máxima de caída
constexpr float WALL_SLIDE_SPEED = 110.0f; // velocidad máxima al deslizarse por una pared
constexpr float WALL_JUMP_PUSH   = 380.0f; // empuje horizontal del salto en pared (acorde a WALK_SPEED)
constexpr float WALL_JUMP_LOCK   = 0.18f;  // tiempo en que el empuje manda sobre el teclado
constexpr float COYOTE_TIME  = 0.08f;    // margen para saltar justo después de salir de un borde
constexpr float JUMP_BUFFER  = 0.10f;    // margen para saltar si pulsas un poco antes de tocar suelo

// Tamaño de la caja de colisión del jugador
constexpr float PLAYER_W        = 26.0f;
constexpr float PLAYER_H        = 58.0f;
constexpr float PLAYER_CROUCH_H = 38.0f;

// --- Enemigos ---------------------------------------------------------------
constexpr float ENEMY_W = 28.0f;
constexpr float ENEMY_H = 58.0f;
constexpr float ENEMY_PATROL_SPEED = 90.0f;   // px/s patrullando
constexpr float ENEMY_CHASE_SPEED  = 190.0f;  // px/s yendo a tu última posición
constexpr float ENEMY_SLOW_FACTOR  = 0.6f;    // el enemigo del nivel 1 (tutorial) es más lento
constexpr float ENEMY_TURN_PAUSE   = 0.8f;    // pausa al llegar a un borde antes de girarse
constexpr float ENEMY_KEEP_DISTANCE = 150.0f; // al verte se acerca hasta esta distancia
constexpr float SEARCH_TIME     = 5.0f;       // segundos buscando antes de volver a patrullar
constexpr float SEARCH_TURN     = 1.2f;       // cada cuánto mira al otro lado mientras busca

// --- Visión (linterna) -----------------------------------------------------
constexpr float VISION_RANGE    = 260.0f;     // alcance del cono (px)
constexpr float VISION_ANGLE    = 48.0f;      // apertura total del cono (grados)
constexpr float VISION_TILT     = 10.0f;      // la linterna apunta un poco hacia abajo (grados)
constexpr float CROUCH_VISION   = 0.6f;       // agachado solo te ven al 60 % del alcance
constexpr int   VISION_RAYS     = 32;         // rayos para dibujar el cono

// --- Iluminación -----------------------------------------------------------
constexpr float DARKNESS        = 0.88f;      // 0 = sin oscuridad, 1 = negro total
constexpr float PLAYER_LIGHT_RADIUS = 115.0f; // halo del jugador
constexpr float LAMP_LIGHT_RADIUS   = 150.0f; // lámparas de emergencia

// --- Cámara ---------------------------------------------------------------
constexpr float CAMERA_LERP = 6.0f;      // más alto = la cámara sigue más rápido

} // namespace cfg
