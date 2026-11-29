// main.cpp — punto de entrada, lógica de la partida y orden de dibujo.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include "raylib.h"
#include "raymath.h"
#include "art.h"
#include "audio.h"
#include "config.h"
#include "game.h"
#include "hud.h"
#include "levels.h"

static void showMessage(Game& g, const std::string& text) {
    g.message = text;
    g.messageTimer = 2.0f;
}

// Volumen de un sonido según lo lejos que esté del jugador (los lejanos suenan flojito)
static float volumeAt(const Game& g, Vector2 pos, float base = 1.0f) {
    float d = Vector2Distance(pos, g.player.center());
    return base * Clamp(1.0f - d / 1400.0f, 0.15f, 1.0f);
}

static SoldierStyle styleOf(const Enemy& e) {
    if (e.isBoss)  return bossStyle();
    if (e.isHeavy) return heavyStyle();
    return guardStyle();
}

// Carga el nivel 'index' y deja todo listo para empezar
static void startLevel(Game& g, int index) {
    g.levelIndex = index;
    g.level.load(*LEVELS[index]);
    g.player.reset(g.level.playerStart);

    // Crear los enemigos con el daño y la cadencia de este nivel. El del nivel 1 es más lento.
    int li = std::min(index, 4);
    g.enemies.clear();
    float speedFactor = (index == 0) ? cfg::ENEMY_SLOW_FACTOR : 1.0f;
    for (Vector2 spawn : g.level.enemySpawns) {
        Enemy e = makeEnemy(spawn, speedFactor);
        e.damage = cfg::ENEMY_DAMAGE[li];
        e.fireInterval = cfg::ENEMY_FIRE_INTERVAL[li];
        g.enemies.push_back(e);
    }
    // La llave: en el nivel del jefe la lleva él; si no, un guardia normal elegido al azar.
    // (Se elige antes de añadir a los Pesados para que siempre sea un guardia normal.)
    g.key = Key{};
    int normalCount = (int)g.enemies.size();
    for (Vector2 spawn : g.level.heavySpawns) {
        Enemy e = makeHeavy(spawn);
        e.damage = cfg::ENEMY_DAMAGE[li];   // daño de cada bala de escopeta
        g.enemies.push_back(e);
    }
    if (g.level.hasBoss) {
        Enemy boss = makeBoss(g.level.bossSpawn);
        boss.hasKey = true;
        g.enemies.push_back(boss);
    } else if (normalCount > 0) {
        g.enemies[GetRandomValue(0, normalCount - 1)].hasKey = true;
    }
    for (bool& done : g.tutorialDone) done = false;

    g.bullets.clear();
    g.fx.clear();
    g.alert = AlertInfo{};
    g.levelTime = 0;
    g.takedownTarget = -1;
    g.messageTimer = 0;
    g.camera.target = g.player.center();
    g.screen = Screen::Playing;
}

// Elimina al enemigo 'i'. Si llevaba la llave, la suelta.
static void killEnemy(Game& g, int i) {
    Enemy& e = g.enemies[i];
    e.alive = false;
    g.tutorialDone[3] = true;   // tutorial: "abatir"
    g.fx.burst(e.center(), styleOf(e).armor);
    if (e.isBoss) {
        showMessage(g, "¡Jefe derrotado!");
        playSound("jefe_derrotado");
        g.fx.shake(12);
    } else {
        playSound("eliminado", volumeAt(g, e.center()));
    }
    if (e.hasKey) {
        e.hasKey = false;
        g.key.onMap = true;
        g.key.box.x = e.center().x - g.key.box.width / 2;
        g.key.box.y = e.center().y - g.key.box.height / 2;
        g.key.vel = {0, -250};   // salta un poco hacia arriba al soltarse
        showMessage(g, "¡Soltó la llave!");
    }
}

// Daño al jugador con todos sus efectos (número flotante, temblor, chispas y sonido)
static void hurtPlayer(Game& g, int amount, Vector2 from) {
    if (!g.player.takeDamage(amount, from)) return;   // era invulnerable
    Vector2 c = g.player.center();
    g.fx.text({c.x, g.player.box.y - 10}, TextFormat("-%d", amount), {255, 80, 70, 255});
    g.fx.sparks(c, 8, {140, 210, 255, 255});
    g.fx.shake(7);
    playSound("dano");
}

// Mueve la cámara suavemente hacia el jugador sin salirse de los bordes del nivel
static void updateCamera(Camera2D& cam, const Player& p, const Level& level, float dt) {
    Vector2 goal = p.center();
    // lerp: cada frame avanza una fracción de la distancia que falta
    float t = 1.0f - std::exp(-cfg::CAMERA_LERP * dt);
    cam.target = Vector2Lerp(cam.target, goal, t);

    // Limitar a los bordes del nivel (si el nivel es más pequeño que la pantalla, centrar).
    // Abajo se deja un margen extra para que el panel de vida no tape al jugador.
    float halfW = cfg::SCREEN_W / 2.0f, halfH = cfg::SCREEN_H / 2.0f;
    float lw = level.pixelWidth(), lh = level.pixelHeight() + cfg::CAMERA_BOTTOM_MARGIN;
    cam.target.x = (lw > cfg::SCREEN_W) ? Clamp(cam.target.x, halfW, lw - halfW) : lw / 2;
    cam.target.y = (lh > cfg::SCREEN_H) ? Clamp(cam.target.y, halfH, lh - halfH) : lh / 2;
}

// ¿A qué enemigo puedes abatir ahora? Tiene que estar cerca y no estar viéndote.
static int findTakedownTarget(const Game& g) {
    Vector2 pc = g.player.center();
    for (int i = 0; i < (int)g.enemies.size(); i++) {
        const Enemy& e = g.enemies[i];
        if (!e.alive || e.state == EnemyState::Chase) continue;
        Vector2 ec = e.center();
        if (std::fabs(ec.x - pc.x) <= cfg::TAKEDOWN_RANGE && std::fabs(ec.y - pc.y) <= 40) return i;
    }
    return -1;
}

static void updatePlaying(Game& g, float dt) {
    g.levelTime += dt;
    PlayerInput in = readPlayerInput(g.camera);
    Player& p = g.player;
    p.update(dt, g.level, in);
    if (IsKeyPressed(KEY_R)) { startLevel(g, g.levelIndex); return; }

    // --- Tu disparo: hace ruido y los enemigos cercanos van a investigar ---
    if (in.shoot && p.shootCooldown <= 0) {
        g.bullets.push_back(makeBullet(p.gunTip(), p.aimAngle, cfg::PLAYER_BULLET_SPEED, true, 1));
        p.shootCooldown = cfg::PLAYER_FIRE_COOLDOWN;
        p.muzzleTimer = 0.06f;
        makeNoise(g.enemies, g.alert, p.center(), cfg::NOISE_RADIUS);
        playSound("disparo", 0.8f);
        g.tutorialDone[2] = true;   // tutorial: "disparar"
    }
    // Tutorial: "moverte" y "saltar"
    if (std::fabs(p.vel.x) > 20 && p.onGround) g.tutorialDone[0] = true;
    if (in.jumpPressed) g.tutorialDone[1] = true;

    // Pasos: si caminas de pie hacen ruido y los guardias cercanos lo oyen (agachado eres silencioso)
    if (p.onGround && !p.crouching && std::fabs(p.vel.x) > cfg::FOOTSTEP_SPEED)
        makeNoise(g.enemies, g.alert, p.center(), cfg::HEARING_RADIUS);

    // --- Abatir con E (silencioso) ---
    g.takedownTarget = findTakedownTarget(g);
    if (in.takedown && g.takedownTarget >= 0) {
        if (g.enemies[g.takedownTarget].isBoss) {
            showMessage(g, "No puedes abatir al jefe");
        } else {
            playSound("golpe");
            killEnemy(g, g.takedownTarget);
        }
    }

    // --- Enemigos: se mueven y piden atacar ---
    updateEnemies(g.enemies, g.level, p, g.alert, dt);
    bool alertSounded = false;
    for (Enemy& e : g.enemies) {
        if (!e.alive) continue;
        if (e.justSpotted && !alertSounded) {   // un solo pitido aunque te vean varios a la vez
            playSound("alerta", 0.7f);
            alertSounded = true;
        }
        if (e.wantsShoot) {
            // Apuntan adelantándose: a dónde estarás cuando llegue la bala
            Vector2 from = e.gunPos(), to = p.center();
            float travel = Vector2Distance(from, to) / cfg::ENEMY_BULLET_SPEED;
            to.x += p.vel.x * travel * cfg::ENEMY_AIM_LEAD;
            to.y += p.vel.y * travel * cfg::ENEMY_AIM_LEAD;
            float spread = GetRandomValue(-100, 100) / 100.0f * cfg::ENEMY_AIM_SPREAD * DEG2RAD;
            float angle = std::atan2(to.y - from.y, to.x - from.x) + spread;
            if (e.isHeavy) {
                // Escopeta: 3 balas a la vez (arriba, centro y abajo) con alcance corto
                for (int k = -1; k <= 1; k++) {
                    Bullet b = makeBullet(from, angle + k * cfg::SHOTGUN_SPREAD * DEG2RAD,
                                          cfg::ENEMY_BULLET_SPEED, false, e.damage);
                    b.life = cfg::SHOTGUN_RANGE / cfg::ENEMY_BULLET_SPEED;
                    g.bullets.push_back(b);
                }
                playSound("escopeta", volumeAt(g, from));
            } else {
                g.bullets.push_back(makeBullet(from, angle, cfg::ENEMY_BULLET_SPEED, false, e.damage));
                playSound("disparo_enemigo", volumeAt(g, from, 0.8f));
            }
            e.muzzleTimer = 0.07f;
        }
        if (e.wantsMelee) {
            playSound("golpe");
            hurtPlayer(g, e.damage, e.center());
        }
    }

    // --- Balas: chocan con muros, enemigos o contigo ---
    std::vector<Vector2> wallHits;
    updateBullets(g.bullets, g.level, dt, wallHits);
    for (Vector2 hit : wallHits) {   // chispas al pegar en metal
        g.fx.sparks(hit, 6, {255, 205, 120, 255});
        playSound("impacto", volumeAt(g, hit, 0.35f));
    }
    for (Bullet& b : g.bullets) {
        if (b.fromPlayer) {
            for (int i = 0; i < (int)g.enemies.size(); i++) {
                Enemy& e = g.enemies[i];
                if (!e.alive || !CheckCollisionPointRec(b.pos, e.box)) continue;
                b.alive = false;
                // Cada disparo quita PLAYER_SHOT_DAMAGE: guardia 1 disparo, Pesado 3, jefe 5
                e.hp -= cfg::PLAYER_SHOT_DAMAGE;
                e.hurtTimer = 0.15f;
                if (e.isBoss) e.bossAlerted = true;
                g.fx.sparks(b.pos, 8, {255, 230, 150, 255});
                g.fx.text({e.center().x, e.box.y - 12}, TextFormat("-%d", cfg::PLAYER_SHOT_DAMAGE), {255, 220, 90, 255});
                if (e.hp <= 0) killEnemy(g, i);
                else playSound("impacto", 0.7f);
                break;
            }
        } else if (CheckCollisionPointRec(b.pos, p.box)) {
            hurtPlayer(g, b.damage, b.pos);
            b.alive = false;
        }
    }

    // --- Llave tirada: cae al suelo y se recoge al tocarla ---
    if (g.key.onMap) {
        g.key.vel.y = std::fmin(g.key.vel.y + cfg::GRAVITY_DOWN * dt, cfg::MAX_FALL);
        g.level.moveBox(g.key.box, g.key.vel, dt);
        if (CheckCollisionRecs(p.box, g.key.box)) {
            g.key.onMap = false;
            g.key.carried = true;
            g.tutorialDone[4] = true;   // tutorial: "recoger la llave"
            showMessage(g, "¡Tienes la llave! Ve a la puerta");
            playSound("llave");
        }
    }

    // --- Puerta: con la llave se completa el nivel ---
    if (CheckCollisionRecs(p.box, g.level.door)) {
        if (g.key.carried) {
            g.screen = Screen::LevelComplete;
            playSound("puerta");
        } else if (g.messageTimer <= 0) {
            showMessage(g, "Necesitas la llave");
        }
    }

    if (p.hp <= 0) g.screen = Screen::Dead;
    if (g.messageTimer > 0) g.messageTimer -= dt;
    g.fx.update(dt);
    updateCamera(g.camera, p, g.level, dt);
}

static void updateGame(Game& g, float dt) {
    switch (g.screen) {
    case Screen::Title:
        if (IsKeyPressed(KEY_ENTER)) startLevel(g, 0);
        break;
    case Screen::Playing:
        updatePlaying(g, dt);
        break;
    case Screen::Dead:
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) startLevel(g, g.levelIndex);
        break;
    case Screen::LevelComplete:
        if (IsKeyPressed(KEY_ENTER)) {
            if (g.levelIndex + 1 < (int)LEVELS.size()) startLevel(g, g.levelIndex + 1);
            else g.screen = Screen::Victory;
        }
        break;
    case Screen::Victory:
        if (IsKeyPressed(KEY_ENTER)) g.screen = Screen::Title;
        break;
    }
}

// --- Dibujo -------------------------------------------------------------------

static void drawWorld(const Game& g) {
    float time = (float)GetTime();
    Rectangle view = cameraView(g.renderCam);
    drawLevelDecor(g.level, view, time);
    // Relleno de metal bajo el nivel (se ve en el margen que deja la cámara para el HUD)
    DrawRectangle(0, (int)g.level.pixelHeight(), (int)g.level.pixelWidth(), (int)cfg::CAMERA_BOTTOM_MARGIN + 20, {24, 34, 34, 255});
    drawLevelTiles(g.level, view);
    drawDoor(g.level.door, g.key.carried, time);

    // Llave en el suelo: flota un poco y brilla
    if (g.key.onMap) {
        Vector2 c = {g.key.box.x + g.key.box.width / 2, g.key.box.y + g.key.box.height / 2 - 4 + 3 * std::sin(time * 4)};
        DrawCircleGradient(c, 30, Fade({255, 210, 60, 255}, 0.35f), Fade({255, 210, 60, 255}, 0));
        drawKeyShape({c.x - 8, c.y}, 1.0f, {255, 205, 60, 255});
    }

    // Conos de las linternas teñidos por estado (amarillo / naranja / rojo)
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        Color c = coneColor(e);
        c.a = 60;
        drawConeGradient(e.eye(), e.cone, e.visionRange, c);
    }

    // Enemigos
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        Vector2 feet = {e.box.x + e.box.width / 2, e.box.y + e.box.height};
        drawSoldier(styleOf(e), feet, e.scale(), e.facing, e.lookAngle, e.animTime, false, false, e.hurtTimer > 0);
        if (e.muzzleTimer > 0) DrawCircleV(e.gunPos(), 7 * e.scale(), {255, 220, 130, 255});
    }

    // Jugador (parpadea mientras es invulnerable)
    const Player& p = g.player;
    bool blinkHidden = p.invulnTimer > 0 && std::fmod(p.invulnTimer, 0.12f) < 0.06f;
    if (!blinkHidden)
        drawSoldier(playerStyle(), p.feet(), 1.0f, p.facing, p.aimAngle, p.animTime, p.crouching, !p.onGround, false);
    if (p.muzzleTimer > 0) DrawCircleV(p.gunTip(), 8, {255, 235, 160, 255});
}

// Las luces que recortan la oscuridad
static void drawLights(Game& g) {
    g.lighting.begin(g.renderCam, cfg::DARKNESS);
    g.lighting.circle(g.player.center(), cfg::PLAYER_LIGHT_RADIUS, 0.95f);   // halo del jugador
    for (Vector2 lamp : g.level.lamps) g.lighting.circle(lamp, cfg::LAMP_LIGHT_RADIUS, 0.8f);
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        g.lighting.cone(e.eye(), e.cone, e.visionRange, 0.95f);
        if (e.muzzleTimer > 0) g.lighting.circle(e.gunPos(), 120, 0.8f);    // fogonazo enemigo
    }
    Rectangle d = g.level.door;
    g.lighting.circle({d.x + d.width / 2, d.y + d.height / 2}, 100, 0.75f);  // la puerta brilla
    if (g.key.onMap)
        g.lighting.circle({g.key.box.x + 10, g.key.box.y + 10}, 80, 0.85f);  // la llave brilla
    if (g.player.muzzleTimer > 0) g.lighting.circle(g.player.gunTip(), 150, 0.8f);  // tu fogonazo
    g.lighting.end();
}

// Lo que se ve incluso en la oscuridad
static void drawOverDarkness(const Game& g) {
    const Player& p = g.player;
    // Visores de los enemigos (brillan en la oscuridad)
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        Color eyeColor = (e.state == EnemyState::Chase) ? Color{255, 60, 40, 255} : styleOf(e).visor;
        Vector2 eye = e.eye();
        float s = e.scale();
        DrawCircleGradient(eye, 9 * s, Fade(eyeColor, 0.45f), Fade(eyeColor, 0));
        DrawRectangleRec({e.facing > 0 ? eye.x - 4 * s : eye.x - 5 * s, eye.y - 2 * s, 9 * s, 3 * s}, eyeColor);
        // Línea de puntería roja punteada cuando te está viendo
        if (e.state == EnemyState::Chase && e.seesPlayer)
            DrawLineDashed(e.gunPos(), p.center(), 6, 6, Fade({255, 60, 50, 255}, 0.55f));
    }

    // Tu línea de puntería (amarilla, tenue) hacia la mira
    if (g.screen == Screen::Playing) {
        Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), g.renderCam);
        DrawLineEx(p.gunTip(), mouseWorld, 1.5f, Fade({255, 215, 70, 255}, 0.3f));
    }

    drawBullets(g.bullets);   // las balas brillan
    g.fx.draw();              // chispas, partículas y números de daño

    // Marca de tu última posición conocida
    bool investigating = false;
    for (const Enemy& e : g.enemies)
        if (e.alive && e.state == EnemyState::Investigate) investigating = true;
    if (investigating) {
        Vector2 m = g.alert.lastKnown;
        float pulse = 10 + 3 * std::sin((float)GetTime() * 8);
        DrawLineEx({m.x - pulse, m.y - pulse}, {m.x + pulse, m.y + pulse}, 3, {255, 70, 50, 220});
        DrawLineEx({m.x - pulse, m.y + pulse}, {m.x + pulse, m.y - pulse}, 3, {255, 70, 50, 220});
        DrawCircleLinesV(m, pulse + 6, {255, 70, 50, 160});
    }

    // "E" sobre el enemigo que puedes abatir
    if (g.screen == Screen::Playing && g.takedownTarget >= 0) {
        const Enemy& e = g.enemies[g.takedownTarget];
        int x = (int)(e.box.x + e.box.width / 2), y = (int)e.box.y - 36;
        DrawRectangleRounded({(float)x - 14, (float)y - 2, 28, 28}, 0.3f, 4, Fade(BLACK, 0.75f));
        DrawRectangleRoundedLinesEx({(float)x - 14, (float)y - 2, 28, 28}, 0.3f, 4, 2, {255, 215, 70, 255});
        DrawText("E", x - MeasureText("E", 22) / 2, y + 2, 22, {255, 215, 70, 255});
    }
}

int main(int argc, char** argv) {
    // Opciones para desarrollo:
    //   --captura archivo.png  guarda una captura tras 90 frames y sale
    //   --nivel N              empieza directamente en el nivel N (sin pantalla de inicio)
    //   --pos COL FILA         coloca al jugador en ese bloque del mapa (con --nivel)
    std::string captureFile;
    int startIndex = -1, posCol = -1, posRow = -1;
    for (int i = 1; i + 1 < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--captura") captureFile = argv[i + 1];
        if (arg == "--nivel") startIndex = std::max(0, std::min(std::atoi(argv[i + 1]) - 1, (int)LEVELS.size() - 1));
        if (arg == "--pos" && i + 2 < argc) { posCol = std::atoi(argv[i + 1]); posRow = std::atoi(argv[i + 2]); }
    }
    int frameCount = 0;

    InitWindow(cfg::SCREEN_W, cfg::SCREEN_H, "Sombra y Llave");
    InitAudioDevice();
    initAudio();
    SetTargetFPS(60);

    Game game;
    game.camera.offset = {cfg::SCREEN_W / 2.0f, cfg::SCREEN_H / 2.0f};  // el target queda en el centro
    game.camera.zoom   = 1.0f;
    game.lighting.init(cfg::SCREEN_W, cfg::SCREEN_H);
    startLevel(game, std::max(startIndex, 0));     // carga un nivel para tener fondo detrás del título
    if (startIndex < 0) game.screen = Screen::Title;
    if (posCol >= 0) {   // los pies quedan en el fondo del bloque elegido
        game.player.reset({posCol * cfg::TILE + cfg::TILE / 2, (posRow + 1) * cfg::TILE});
        game.camera.target = game.player.center();
    }

    while (!WindowShouldClose()) {
        // Limitar dt para que un tirón (por ej. mover la ventana) no atraviese paredes
        float dt = std::fmin(GetFrameTime(), 1.0f / 30.0f);
        // Al capturar, el mouse se fija a la derecha del centro para que la mira salga en la imagen
        if (!captureFile.empty()) SetMousePosition(cfg::SCREEN_W * 3 / 4, cfg::SCREEN_H / 2);
        updateAudio();
        updateGame(game, dt);

        // Durante el juego el cursor del sistema se oculta: se usa la mira
        if (game.screen == Screen::Playing && !IsCursorHidden()) HideCursor();
        if (game.screen != Screen::Playing && IsCursorHidden()) ShowCursor();

        // Cámara de dibujo = cámara normal + temblor
        game.renderCam = game.camera;
        Vector2 shake = game.fx.shakeOffset();
        game.renderCam.offset.x += shake.x;
        game.renderCam.offset.y += shake.y;

        drawLights(game);   // se prepara antes de BeginDrawing (dibuja en su propia textura)

        BeginDrawing();
        ClearBackground({14, 26, 28, 255});
        drawBackground(game.renderCam);   // fondo con parallax (coordenadas de pantalla)
        BeginMode2D(game.renderCam);
            drawWorld(game);
        EndMode2D();
        game.lighting.draw();             // capa de oscuridad encima del mundo
        BeginMode2D(game.renderCam);
            drawOverDarkness(game);       // visores, balas y efectos que se ven en la oscuridad
        EndMode2D();
        drawHUD(game);
        drawScreens(game);
        EndDrawing();

        if (!captureFile.empty() && ++frameCount == 90) { TakeScreenshot(captureFile.c_str()); break; }
    }

    game.lighting.unload();
    unloadAudio();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
