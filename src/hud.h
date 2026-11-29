// hud.h — interfaz en pantalla: vida, estado, tiempo, nivel, llave, jefe, tutorial y pantallas.
#pragma once

struct Game;

void drawHUD(const Game& g);       // durante el juego
void drawScreens(const Game& g);   // inicio, "Te abatieron", "Nivel completado", victoria
