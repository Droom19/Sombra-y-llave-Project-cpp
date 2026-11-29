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

// --- Cámara ---------------------------------------------------------------
constexpr float CAMERA_LERP = 6.0f;      // más alto = la cámara sigue más rápido

} // namespace cfg
