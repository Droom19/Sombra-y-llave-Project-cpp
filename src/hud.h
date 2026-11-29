// hud.h — on-screen interface: health, status, time, level, key, boss, tutorial and screens.
#pragma once

struct Game;

void drawHUD(const Game& g);       // during gameplay
void drawScreens(const Game& g);   // title, "Taken down", "Level complete", victory
