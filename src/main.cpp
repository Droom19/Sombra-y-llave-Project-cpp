// main.cpp — punto de entrada del juego.
// Fase 0: solo abre una ventana vacía y la cierra bien.
#include "raylib.h"

int main() {
    InitWindow(1280, 720, "Sombra y Llave");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {   // se cierra con la X o con ESC
        BeginDrawing();
        ClearBackground(DARKGRAY);
        DrawText("Fase 0: ventana funcionando", 40, 40, 30, RAYWHITE);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
