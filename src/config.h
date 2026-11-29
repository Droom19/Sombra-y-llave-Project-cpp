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
constexpr float SEARCH_TIME     = 5.0f;       // segundos buscando antes de volver a patrullar
constexpr float SEARCH_TURN     = 1.2f;       // cada cuánto mira al otro lado mientras busca

// Percepción extra de los guardias
constexpr float HEARING_RADIUS  = 230.0f;     // oyen tus pasos si caminas de pie a esta distancia
constexpr float FOOTSTEP_SPEED  = 150.0f;     // a partir de esta velocidad (y de pie) haces ruido al caminar
constexpr float GLANCE_MIN      = 3.0f;       // patrullando, miran hacia atrás cada 3-6 s...
constexpr float GLANCE_MAX      = 6.0f;
constexpr float GLANCE_TIME     = 0.7f;       // ...durante este tiempo

// --- Combate ---------------------------------------------------------------
constexpr int   PLAYER_MAX_HP       = 15;     // vida del jugador (completa al empezar cada nivel)
constexpr float PLAYER_INVULN_TIME  = 0.5f;   // invulnerabilidad tras recibir daño
constexpr float KNOCKBACK_X         = 300.0f; // empujón al recibir daño
constexpr float KNOCKBACK_Y         = 220.0f;
constexpr float PLAYER_FIRE_COOLDOWN = 0.25f; // tiempo mínimo entre tus disparos
constexpr float PLAYER_BULLET_SPEED = 1400.0f;
constexpr int   PLAYER_SHOT_DAMAGE  = 4;      // lo que quita cada disparo tuyo
constexpr float NOISE_RADIUS        = 650.0f; // tus disparos se oyen hasta esta distancia
constexpr float TAKEDOWN_RANGE      = 64.0f;  // distancia para abatir con E

constexpr int   ENEMY_HP            = 4;      // guardia normal: muere de 1 disparo
constexpr float ENEMY_BULLET_SPEED  = 800.0f;
constexpr float ENEMY_AIM_SPREAD    = 4.0f;   // imprecisión de su puntería (grados)
constexpr float ENEMY_AIM_LEAD      = 0.7f;   // cuánto se adelantan a tu movimiento al apuntar (0 = nada)
constexpr float ENEMY_REACTION      = 0.25f;  // tardan esto en disparar la primera vez que te ven
constexpr float MELEE_RANGE         = 52.0f;  // a esta distancia te golpean cuerpo a cuerpo
constexpr float MELEE_INTERVAL      = 0.8f;   // segundos entre golpes

// Por nivel (índice 0 = nivel 1 ... 4 = nivel 5)
constexpr int   ENEMY_DAMAGE[5]        = {2, 2, 3, 3, 3};               // daño por golpe (dpg)
constexpr float ENEMY_FIRE_INTERVAL[5] = {1.2f, 1.05f, 0.9f, 0.75f, 0.6f}; // segundos entre disparos

// --- Pesado: entre el guardia y el jefe, con escopeta --------------------------
constexpr float HEAVY_SCALE        = 1.2f;   // 1.2 veces más grande que un guardia
constexpr int   HEAVY_HP           = 12;     // 3 disparos
constexpr float HEAVY_SPEED_FACTOR = 0.8f;
constexpr float HEAVY_FIRE_INTERVAL = 1.6f;  // segundos entre disparos de escopeta
constexpr float SHOTGUN_SPREAD     = 12.0f;  // ángulo entre las 3 balas (arriba, centro, abajo)
constexpr float SHOTGUN_RANGE      = 380.0f; // alcance de las balas de escopeta (px)

// --- Jefe (nivel 5) ----------------------------------------------------------
constexpr const char* BOSS_NAME   = "COMANDANTE KRAG";
constexpr float BOSS_W            = ENEMY_W * 1.5f;   // 1.5 veces más grande
constexpr float BOSS_H            = ENEMY_H * 1.5f;
constexpr int   BOSS_HP           = 20;     // 5 disparos
constexpr int   BOSS_DAMAGE       = 5;      // su daño por disparo o golpe
constexpr float BOSS_FIRE_INTERVAL = 1.0f;  // segundos entre sus disparos
constexpr float BOSS_SPEED_FACTOR = 0.8f;   // armadura pesada: algo más lento
constexpr float BOSS_VISION_RANGE = 380.0f; // linterna más larga...
constexpr float BOSS_VISION_ANGLE = 70.0f;  // ...y más ancha

// --- Visión (linterna) -----------------------------------------------------
constexpr float VISION_RANGE    = 260.0f;     // alcance del cono (px)
constexpr float VISION_ANGLE    = 48.0f;      // apertura total del cono (grados)
constexpr float VISION_TILT     = 10.0f;      // la linterna apunta un poco hacia abajo (grados)
constexpr float CROUCH_VISION   = 0.6f;       // agachado solo te ven al 60 % del alcance
constexpr int   VISION_RAYS     = 32;         // rayos para dibujar el cono

// --- Iluminación -----------------------------------------------------------
constexpr float DARKNESS        = 0.85f;      // 0 = sin oscuridad, 1 = opaco total
constexpr unsigned char DARKNESS_RGB[3] = {4, 12, 14};  // color de la penumbra (verde azulado muy oscuro)
constexpr float PLAYER_LIGHT_RADIUS = 115.0f; // halo del jugador
constexpr float LAMP_LIGHT_RADIUS   = 150.0f; // lámparas de emergencia

// --- Cámara ---------------------------------------------------------------
constexpr float CAMERA_LERP = 6.0f;      // más alto = la cámara sigue más rápido
constexpr float CAMERA_BOTTOM_MARGIN = 110.0f; // espacio extra bajo el nivel para que el HUD no tape al jugador

} // namespace cfg
