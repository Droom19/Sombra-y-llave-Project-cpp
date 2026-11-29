// main.cpp — punto de entrada y bucle principal.
// Fase 3: enemigos con linterna, oscuridad y estados de alerta.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include "raylib.h"
#include "raymath.h"
#include "config.h"
#include "enemy.h"
#include "level.h"
#include "levels.h"
#include "lighting.h"
#include "player.h"

// La llave: puede estar tirada en el mapa (cae con gravedad) o en manos del jugador
struct Key {
    Rectangle box{0, 0, 20, 20};
    Vector2   vel{0, 0};
    bool onMap   = false;   // visible en el mundo
    bool carried = false;   // la tiene el jugador
};

// Todo el estado de una partida
struct Game {
    int    levelIndex = 0;
    Level  level;
    Player player;
    Key    key;
    std::vector<Enemy> enemies;
    AlertInfo alert;
    Lighting  lighting;
    Camera2D camera{};
    std::string message;    // aviso temporal en pantalla
    float  messageTimer = 0;
    bool   victory = false;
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

    // Crear los enemigos. El del nivel 1 (tutorial) es más lento.
    g.enemies.clear();
    float speedFactor = (index == 0) ? cfg::ENEMY_SLOW_FACTOR : 1.0f;
    for (Vector2 spawn : g.level.enemySpawns) g.enemies.push_back(makeEnemy(spawn, speedFactor));
    g.alert = AlertInfo{};

    // Provisional: la llave aparece en el sitio de un enemigo elegido al azar.
    // En la Fase 4 (cuando se pueda eliminar enemigos) la llevará ese enemigo y la soltará al morir.
    g.key = Key{};
    if (!g.level.enemySpawns.empty()) {
        int i = GetRandomValue(0, (int)g.level.enemySpawns.size() - 1);
        Vector2 p = g.level.enemySpawns[i];
        g.key.box.x = p.x - g.key.box.width / 2;
        g.key.box.y = p.y - g.key.box.height;
        g.key.onMap = true;
    }

    g.camera.target = g.player.center();
    g.victory = false;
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

static void updateGame(Game& g, float dt) {
    if (g.victory) {
        if (IsKeyPressed(KEY_ENTER)) startLevel(g, 0);
        return;
    }

    g.player.update(dt, g.level, readPlayerInput(g.camera));
    if (IsKeyPressed(KEY_R)) startLevel(g, g.levelIndex);
    updateEnemies(g.enemies, g.level, g.player, g.alert, dt);

    // Llave tirada: cae al suelo y se recoge al tocarla
    if (g.key.onMap) {
        g.key.vel.y = std::fmin(g.key.vel.y + cfg::GRAVITY_DOWN * dt, cfg::MAX_FALL);
        g.level.moveBox(g.key.box, g.key.vel, dt);
        if (CheckCollisionRecs(g.player.box, g.key.box)) {
            g.key.onMap = false;
            g.key.carried = true;
            showMessage(g, "¡Tienes la llave! Ve a la puerta");
        }
    }

    // Puerta: con la llave se completa el nivel
    if (CheckCollisionRecs(g.player.box, g.level.door)) {
        if (g.key.carried) {
            if (g.levelIndex + 1 < (int)LEVELS.size()) {
                startLevel(g, g.levelIndex + 1);
                showMessage(g, "Nivel " + std::to_string(g.levelIndex + 1));
            } else {
                g.victory = true;
            }
        } else if (g.messageTimer <= 0) {
            showMessage(g, "Necesitas la llave");
        }
    }

    if (g.messageTimer > 0) g.messageTimer -= dt;
    updateCamera(g.camera, g.player, g.level, dt);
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
    for (const Enemy& e : g.enemies)
        if (e.alive) DrawRectangleRec(e.box, {170, 40, 40, 255});

    const Player& p = g.player;
    DrawRectangleRec(p.box, {60, 120, 220, 255});
    Vector2 sh = {p.box.x + p.box.width / 2, p.box.y + 18};
    DrawLineEx(sh, {sh.x + std::cos(p.aimAngle) * 30, sh.y + std::sin(p.aimAngle) * 30}, 4, LIGHTGRAY);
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
    g.lighting.end();
}

// Lo que se ve incluso en la oscuridad: ojos de los enemigos y la marca de tu última posición
static void drawOverDarkness(const Game& g) {
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        Color eyeColor = (e.state == EnemyState::Chase) ? Color{255, 60, 40, 255} : Color{255, 200, 80, 255};
        float x = e.box.x + e.box.width / 2 + e.facing * 6.0f, y = e.box.y + 12;
        DrawCircleV({x - 3, y}, 2.2f, eyeColor);
        DrawCircleV({x + 3, y}, 2.2f, eyeColor);
    }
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

static void drawUI(const Game& g) {
    DrawText(TextFormat("Nivel %d / %d", g.levelIndex + 1, (int)LEVELS.size()), 20, 20, 24, RAYWHITE);
    DrawText(g.key.carried ? "Llave: SÍ" : "Llave: no", 20, 50, 20, g.key.carried ? GOLD : GRAY);
    Color sc;
    const char* st = stealthText(g, sc);
    DrawText("Estado:", 20, cfg::SCREEN_H - 40, 22, RAYWHITE);
    DrawText(st, 110, cfg::SCREEN_H - 40, 22, sc);

    if (g.messageTimer > 0) {
        int w = MeasureText(g.message.c_str(), 30);
        DrawText(g.message.c_str(), cfg::SCREEN_W / 2 - w / 2, 120, 30, RAYWHITE);
    }
    if (g.victory) {
        DrawRectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, Fade(BLACK, 0.7f));
        const char* t1 = "¡VICTORIA!";
        const char* t2 = "Pulsa ENTER para volver a empezar";
        DrawText(t1, cfg::SCREEN_W / 2 - MeasureText(t1, 60) / 2, 280, 60, GOLD);
        DrawText(t2, cfg::SCREEN_W / 2 - MeasureText(t2, 24) / 2, 370, 24, RAYWHITE);
    }
    DrawFPS(cfg::SCREEN_W - 100, 20);
}

int main(int argc, char** argv) {
    // Opciones para desarrollo:
    //   --captura archivo.png  guarda una captura tras 90 frames y sale
    //   --nivel N              empieza directamente en el nivel N
    std::string captureFile;
    int startIndex = 0;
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
    startLevel(game, startIndex);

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
        drawUI(game);
        EndDrawing();

        if (!captureFile.empty() && ++frameCount == 90) { TakeScreenshot(captureFile.c_str()); break; }
    }

    game.lighting.unload();
    CloseWindow();
    return 0;
}
