// main.cpp — punto de entrada y bucle principal.
// Fase 1: jugador sobre plataformas con cámara que lo sigue.
#include <cmath>
#include <string>
#include "raylib.h"
#include "raymath.h"
#include "config.h"
#include "level.h"
#include "levels.h"
#include "player.h"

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

int main(int argc, char** argv) {
    // Opción para desarrollo: "--captura archivo.png" guarda una captura tras 90 frames y sale
    std::string captureFile;
    for (int i = 1; i + 1 < argc; i++)
        if (std::string(argv[i]) == "--captura") captureFile = argv[i + 1];
    int frameCount = 0;

    InitWindow(cfg::SCREEN_W, cfg::SCREEN_H, "Sombra y Llave");
    SetTargetFPS(60);

    Level level;
    level.load(TEST_LEVEL);
    Player player;
    player.reset(level.playerStart);

    Camera2D camera{};
    camera.offset = {cfg::SCREEN_W / 2.0f, cfg::SCREEN_H / 2.0f};  // el target queda en el centro
    camera.target = player.center();
    camera.zoom   = 1.0f;

    while (!WindowShouldClose()) {
        // Limitar dt para que un tirón (por ej. mover la ventana) no atraviese paredes
        float dt = std::fmin(GetFrameTime(), 1.0f / 30.0f);

        player.update(dt, level, readPlayerInput(camera));
        if (IsKeyPressed(KEY_R)) player.reset(level.playerStart);
        updateCamera(camera, player, level, dt);

        BeginDrawing();
        ClearBackground({20, 30, 30, 255});
        BeginMode2D(camera);
            level.draw();
            DrawRectangleRec(player.box, {60, 120, 220, 255});
            // Línea de apuntado provisional
            Vector2 sh = {player.box.x + player.box.width / 2, player.box.y + 18};
            DrawLineEx(sh, {sh.x + std::cos(player.aimAngle) * 30, sh.y + std::sin(player.aimAngle) * 30}, 4, LIGHTGRAY);
        EndMode2D();
        DrawText("Fase 1: A/D moverse, W/Espacio saltar (también en paredes), S agacharse, R reiniciar", 20, 20, 20, RAYWHITE);
        DrawFPS(cfg::SCREEN_W - 100, 20);
        EndDrawing();

        if (!captureFile.empty() && ++frameCount == 90) { TakeScreenshot(captureFile.c_str()); break; }
    }

    CloseWindow();
    return 0;
}
