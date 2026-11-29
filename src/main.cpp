// main.cpp — punto de entrada, bucle principal y pantallas.
// Fase 4: disparos, vida, daño, abatir con E y pantallas.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include "raylib.h"
#include "raymath.h"
#include "combat.h"
#include "config.h"
#include "enemy.h"
#include "level.h"
#include "levels.h"
#include "lighting.h"
#include "player.h"

// La llave: la lleva un enemigo, puede estar tirada en el mapa (cae con gravedad) o en tus manos
struct Key {
    Rectangle box{0, 0, 20, 20};
    Vector2   vel{0, 0};
    bool onMap   = false;   // visible en el mundo
    bool carried = false;   // la tiene el jugador
};

// Pantallas del juego
enum class Screen { Title, Playing, Dead, LevelComplete, Victory };

// Todo el estado de una partida
struct Game {
    Screen screen = Screen::Title;
    int    levelIndex = 0;
    Level  level;
    Player player;
    Key    key;
    std::vector<Enemy>  enemies;
    std::vector<Bullet> bullets;
    AlertInfo alert;
    Lighting  lighting;
    Camera2D camera{};
    float  levelTime = 0;       // segundos jugados en este nivel
    int    takedownTarget = -1; // enemigo que puedes abatir ahora con E (-1 = ninguno)
    std::string message;        // aviso temporal en pantalla
    float  messageTimer = 0;
};

static void showMessage(Game& g, const std::string& text) {
    g.message = text;
    g.messageTimer = 2.0f;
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
    // Un enemigo elegido al azar lleva la llave
    g.key = Key{};
    if (!g.enemies.empty())
        g.enemies[GetRandomValue(0, (int)g.enemies.size() - 1)].hasKey = true;

    g.bullets.clear();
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
    if (e.hasKey) {
        e.hasKey = false;
        g.key.onMap = true;
        g.key.box.x = e.center().x - g.key.box.width / 2;
        g.key.box.y = e.center().y - g.key.box.height / 2;
        g.key.vel = {0, -250};   // salta un poco hacia arriba al soltarse
        showMessage(g, "¡Soltó la llave!");
    }
}

// Mueve la cámara suavemente hacia el jugador sin salirse de los bordes del nivel
static void updateCamera(Camera2D& cam, const Player& p, const Level& level, float dt) {
    Vector2 goal = p.center();
    // lerp: cada frame avanza una fracción de la distancia que falta
    float t = 1.0f - std::exp(-cfg::CAMERA_LERP * dt);
    cam.target = Vector2Lerp(cam.target, goal, t);

    // Limitar a los bordes del nivel (si el nivel es más pequeño que la pantalla, centrar)
    float halfW = cfg::SCREEN_W / 2.0f, halfH = cfg::SCREEN_H / 2.0f;
    float lw = level.pixelWidth(), lh = level.pixelHeight();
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
    }

    // --- Abatir con E (silencioso) ---
    g.takedownTarget = findTakedownTarget(g);
    if (in.takedown && g.takedownTarget >= 0) {
        if (g.enemies[g.takedownTarget].isBoss) showMessage(g, "No puedes abatir al jefe");
        else killEnemy(g, g.takedownTarget);
    }

    // --- Enemigos: se mueven y piden atacar ---
    updateEnemies(g.enemies, g.level, p, g.alert, dt);
    for (Enemy& e : g.enemies) {
        if (!e.alive) continue;
        if (e.wantsShoot) {
            Vector2 from = e.gunPos(), to = p.center();
            float spread = GetRandomValue(-100, 100) / 100.0f * cfg::ENEMY_AIM_SPREAD * DEG2RAD;
            float angle = std::atan2(to.y - from.y, to.x - from.x) + spread;
            g.bullets.push_back(makeBullet(from, angle, cfg::ENEMY_BULLET_SPEED, false, e.damage));
        }
        if (e.wantsMelee) p.takeDamage(e.damage, e.center());
    }

    // --- Balas: chocan con muros, enemigos o contigo ---
    updateBullets(g.bullets, g.level, dt);
    for (Bullet& b : g.bullets) {
        if (b.fromPlayer) {
            for (int i = 0; i < (int)g.enemies.size(); i++) {
                if (g.enemies[i].alive && CheckCollisionPointRec(b.pos, g.enemies[i].box)) {
                    killEnemy(g, i);   // un disparo elimina a un enemigo normal
                    b.alive = false;
                    break;
                }
            }
        } else if (CheckCollisionPointRec(b.pos, p.box)) {
            p.takeDamage(b.damage, b.pos);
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
            showMessage(g, "¡Tienes la llave! Ve a la puerta");
        }
    }

    // --- Puerta: con la llave se completa el nivel ---
    if (CheckCollisionRecs(p.box, g.level.door)) {
        if (g.key.carried) g.screen = Screen::LevelComplete;
        else if (g.messageTimer <= 0) showMessage(g, "Necesitas la llave");
    }

    if (p.hp <= 0) g.screen = Screen::Dead;
    if (g.messageTimer > 0) g.messageTimer -= dt;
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

static void drawKey(Vector2 c) {
    float t = (float)GetTime();
    DrawCircleV(c, 18 + 3 * std::sin(t * 4), Fade(GOLD, 0.25f));   // brillo que "late"
    DrawRing(c, 4, 8, 0, 360, 16, GOLD);                            // anillo
    DrawRectangle((int)c.x + 7, (int)c.y - 2, 12, 4, GOLD);          // vástago
    DrawRectangle((int)c.x + 14, (int)c.y + 2, 3, 5, GOLD);          // dientes
}

static void drawWorld(const Game& g) {
    g.level.draw();

    // Puerta: roja cerrada, verde cuando tienes la llave
    Rectangle d = g.level.door;
    Color doorColor = g.key.carried ? Color{40, 200, 90, 255} : Color{200, 40, 40, 255};
    DrawRectangleRec(d, {30, 30, 35, 255});
    DrawRectangleLinesEx(d, 4, doorColor);
    DrawRectangle((int)(d.x + d.width / 2 - 4), (int)(d.y + d.height / 2 - 4), 8, 8, doorColor);

    if (g.key.onMap)
        drawKey({g.key.box.x + g.key.box.width / 2, g.key.box.y + g.key.box.height / 2});

    // Conos de las linternas teñidos por estado (amarillo / naranja / rojo)
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        Color c = coneColor(e);
        c.a = 70;
        drawConeGradient(e.eye(), e.cone, e.visionRange, c);
    }

    // Enemigos y jugador provisionales (el arte llega en la Fase 6)
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        DrawRectangleRec(e.box, {170, 40, 40, 255});
        Vector2 gp = e.gunPos();
        DrawLineEx({gp.x - e.facing * 14.0f, gp.y}, gp, 4, DARKGRAY);
    }

    const Player& p = g.player;
    // Parpadeo mientras es invulnerable: se dibuja solo en algunos frames
    bool blinkHidden = p.invulnTimer > 0 && std::fmod(p.invulnTimer, 0.12f) < 0.06f;
    if (!blinkHidden) {
        DrawRectangleRec(p.box, {60, 120, 220, 255});
        DrawLineEx(p.shoulder(), p.gunTip(), 4, LIGHTGRAY);
    }
    if (p.muzzleTimer > 0) DrawCircleV(p.gunTip(), 7, {255, 230, 150, 255});
}

// Las luces que recortan la oscuridad
static void drawLights(Game& g) {
    g.lighting.begin(g.camera, cfg::DARKNESS);
    g.lighting.circle(g.player.center(), cfg::PLAYER_LIGHT_RADIUS, 0.95f);   // halo del jugador
    for (Vector2 lamp : g.level.lamps) g.lighting.circle(lamp, cfg::LAMP_LIGHT_RADIUS, 0.8f);
    for (const Enemy& e : g.enemies)
        if (e.alive) g.lighting.cone(e.eye(), e.cone, e.visionRange, 0.95f);
    Rectangle d = g.level.door;
    g.lighting.circle({d.x + d.width / 2, d.y + d.height / 2}, 90, 0.7f);    // la puerta brilla
    if (g.key.onMap)
        g.lighting.circle({g.key.box.x + 10, g.key.box.y + 10}, 80, 0.8f);   // la llave brilla
    if (g.player.muzzleTimer > 0) g.lighting.circle(g.player.gunTip(), 140, 0.8f);  // fogonazo
    g.lighting.end();
}

// Lo que se ve incluso en la oscuridad: ojos, balas, marca de tu última posición y la "E"
static void drawOverDarkness(const Game& g) {
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        Color eyeColor = (e.state == EnemyState::Chase) ? Color{255, 60, 40, 255} : Color{255, 200, 80, 255};
        float x = e.box.x + e.box.width / 2 + e.facing * 6.0f, y = e.box.y + 12;
        DrawCircleV({x - 3, y}, 2.2f, eyeColor);
        DrawCircleV({x + 3, y}, 2.2f, eyeColor);
    }
    drawBullets(g.bullets);   // las balas brillan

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
        int x = (int)(e.box.x + e.box.width / 2), y = (int)e.box.y - 34;
        DrawRectangle(x - 13, y - 2, 26, 26, Fade(BLACK, 0.7f));
        DrawRectangleLines(x - 13, y - 2, 26, 26, RAYWHITE);
        DrawText("E", x - MeasureText("E", 22) / 2, y + 1, 22, RAYWHITE);
    }
}

// Estado de sigilo para el HUD
static const char* stealthText(const Game& g, Color& color) {
    bool seen = false, searching = false;
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        if (e.state == EnemyState::Chase) seen = true;
        else if (e.state != EnemyState::Patrol) searching = true;
    }
    if (seen)      { color = {255, 60, 50, 255};  return "DETECTADO"; }
    if (searching) { color = {255, 150, 40, 255}; return "BUSCANDO"; }
    color = {120, 220, 160, 255};
    return "OCULTO";
}

static void drawCenteredText(const char* text, int y, int size, Color color) {
    DrawText(text, cfg::SCREEN_W / 2 - MeasureText(text, size) / 2, y, size, color);
}

// Panel oscuro de fondo + título + subtítulo (para las pantallas)
static void drawOverlay(const char* title, Color titleColor, const char* line1, const char* line2) {
    DrawRectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, Fade(BLACK, 0.72f));
    drawCenteredText(title, 250, 64, titleColor);
    drawCenteredText(line1, 350, 26, RAYWHITE);
    drawCenteredText(line2, 395, 22, LIGHTGRAY);
}

static void drawHUD(const Game& g) {
    const Player& p = g.player;
    // Vida (abajo a la izquierda)
    int x = 20, y = cfg::SCREEN_H - 70;
    DrawText("VIDA", x, y, 20, RAYWHITE);
    DrawRectangle(x + 60, y, 200, 20, {60, 15, 15, 255});
    DrawRectangle(x + 60, y, 200 * p.hp / cfg::PLAYER_MAX_HP, 20, {220, 40, 40, 255});
    DrawRectangleLines(x + 60, y, 200, 20, RAYWHITE);
    DrawText(TextFormat("%d / %d", p.hp, cfg::PLAYER_MAX_HP), x + 272, y, 20, RAYWHITE);
    Color sc;
    const char* st = stealthText(g, sc);
    DrawText("ESTADO", x, y + 30, 20, RAYWHITE);
    DrawText(st, x + MeasureText("ESTADO", 20) + 12, y + 30, 20, sc);

    // Tiempo (arriba al centro)
    int minutes = (int)g.levelTime / 60;
    float seconds = g.levelTime - minutes * 60;
    drawCenteredText(TextFormat("%02d:%04.1f", minutes, seconds), 16, 28, RAYWHITE);

    // Nivel, enemigos y llave (arriba a la derecha)
    int alive = 0;
    for (const Enemy& e : g.enemies) if (e.alive) alive++;
    int rx = cfg::SCREEN_W - 240;
    DrawText(TextFormat("NIVEL %d / %d", g.levelIndex + 1, (int)LEVELS.size()), rx, 16, 22, RAYWHITE);
    DrawText(TextFormat("ENEMIGOS %d / %d", alive, (int)g.enemies.size()), rx, 44, 20, RAYWHITE);
    DrawText(g.key.carried ? "LLAVE: SÍ" : "LLAVE: no", rx, 70, 20, g.key.carried ? GOLD : GRAY);

    if (g.messageTimer > 0) drawCenteredText(g.message.c_str(), 120, 30, RAYWHITE);
}

static void drawScreens(const Game& g) {
    switch (g.screen) {
    case Screen::Title:
        DrawRectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, {12, 20, 20, 255});
        drawCenteredText("SOMBRA Y LLAVE", 200, 72, {120, 220, 200, 255});
        drawCenteredText("A/D moverse   W/Espacio saltar   S agacharse", 330, 22, LIGHTGRAY);
        drawCenteredText("Mouse apuntar   Click disparar   E abatir   R reiniciar", 362, 22, LIGHTGRAY);
        drawCenteredText("Pulsa ENTER para empezar", 460, 30, RAYWHITE);
        break;
    case Screen::Dead:
        drawOverlay("TE ABATIERON", {230, 50, 50, 255}, "Pulsa ENTER o R para reintentar el nivel", "");
        break;
    case Screen::LevelComplete:
        drawOverlay("NIVEL COMPLETADO", {80, 220, 120, 255},
                    TextFormat("Tiempo: %.1f s", g.levelTime),
                    g.levelIndex + 1 < (int)LEVELS.size() ? "Pulsa ENTER para el siguiente nivel"
                                                          : "Pulsa ENTER para terminar");
        break;
    case Screen::Victory:
        drawOverlay("¡VICTORIA!", GOLD, "Escapaste de la base", "Pulsa ENTER para volver al inicio");
        break;
    case Screen::Playing:
        break;
    }
}

int main(int argc, char** argv) {
    // Opciones para desarrollo:
    //   --captura archivo.png  guarda una captura tras 90 frames y sale
    //   --nivel N              empieza directamente en el nivel N (sin pantalla de inicio)
    std::string captureFile;
    int startIndex = -1;
    for (int i = 1; i + 1 < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--captura") captureFile = argv[i + 1];
        if (arg == "--nivel") startIndex = std::max(0, std::min(std::atoi(argv[i + 1]) - 1, (int)LEVELS.size() - 1));
    }
    int frameCount = 0;

    InitWindow(cfg::SCREEN_W, cfg::SCREEN_H, "Sombra y Llave");
    SetTargetFPS(60);

    Game game;
    game.camera.offset = {cfg::SCREEN_W / 2.0f, cfg::SCREEN_H / 2.0f};  // el target queda en el centro
    game.camera.zoom   = 1.0f;
    game.lighting.init(cfg::SCREEN_W, cfg::SCREEN_H);
    startLevel(game, std::max(startIndex, 0));     // carga un nivel para tener fondo detrás del título
    if (startIndex < 0) game.screen = Screen::Title;

    while (!WindowShouldClose()) {
        // Limitar dt para que un tirón (por ej. mover la ventana) no atraviese paredes
        float dt = std::fmin(GetFrameTime(), 1.0f / 30.0f);
        updateGame(game, dt);

        drawLights(game);   // se prepara antes de BeginDrawing (dibuja en su propia textura)

        BeginDrawing();
        ClearBackground({20, 30, 30, 255});
        BeginMode2D(game.camera);
            drawWorld(game);
        EndMode2D();
        game.lighting.draw();          // capa de oscuridad encima del mundo
        BeginMode2D(game.camera);
            drawOverDarkness(game);    // ojos y marcas que se ven en la oscuridad
        EndMode2D();
        drawHUD(game);
        drawScreens(game);
        EndDrawing();

        if (!captureFile.empty() && ++frameCount == 90) { TakeScreenshot(captureFile.c_str()); break; }
    }

    game.lighting.unload();
    CloseWindow();
    return 0;
}
