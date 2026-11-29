// hud.cpp — HUD con paneles al estilo del mockup.
#include "hud.h"
#include <cmath>
#include "art.h"
#include "config.h"
#include "game.h"
#include "levels.h"

namespace {

const Color PANEL_BG     = {8, 16, 18, 215};
const Color PANEL_BORDER = {70, 110, 105, 200};
const Color LABEL        = {140, 165, 160, 255};
const Color TEXT         = {230, 238, 235, 255};

void panel(Rectangle r) {
    DrawRectangleRounded(r, 0.12f, 6, PANEL_BG);
    DrawRectangleRoundedLinesEx(r, 0.12f, 6, 1.5f, PANEL_BORDER);
}

void centeredText(const char* text, int cx, int y, int size, Color color) {
    DrawText(text, cx - MeasureText(text, size) / 2, y, size, color);
}

int bossIndex(const Game& g) {
    for (int i = 0; i < (int)g.enemies.size(); i++)
        if (g.enemies[i].isBoss) return i;
    return -1;
}

// Estado de sigilo: DETECTADO si alguien te ve, BUSCANDO si alguien investiga, si no OCULTO
const char* stealthText(const Game& g, Color& color) {
    bool seen = false, searching = false;
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        if (e.state == EnemyState::Chase) seen = true;
        else if (e.state != EnemyState::Patrol) searching = true;
    }
    if (seen)      { color = {255, 60, 50, 255};  return "DETECTADO"; }
    if (searching) { color = {255, 150, 40, 255}; return "BUSCANDO"; }
    color = {110, 225, 160, 255};
    return "OCULTO";
}

// Panel del tutorial (nivel 1): cada paso se marca con ✓ al cumplirlo
void drawTutorial(const Game& g) {
    static const char* steps[6] = {
        "A / D para moverte",
        "W / Espacio para saltar (también en paredes)",
        "Mouse para apuntar y click izquierdo para disparar",
        "Acércate agachado (S) sin que te vea y pulsa E",
        "Recoge la llave",
        "Ve a la puerta",
    };
    Rectangle r = {16, 12, 500, 6 * 25 + 98};
    panel(r);
    DrawText("TUTORIAL", (int)r.x + 14, (int)r.y + 10, 18, {120, 225, 205, 255});
    for (int i = 0; i < 6; i++) {
        int x = (int)r.x + 14, y = (int)r.y + 38 + i * 25;
        bool done = g.tutorialDone[i];
        Color green = {90, 225, 130, 255};
        // Casilla con una ✓ dibujada con dos líneas (la fuente por defecto no tiene ese símbolo)
        DrawRectangleLines(x, y, 16, 16, done ? green : Color{110, 120, 120, 255});
        if (done) {
            DrawLineEx({(float)x + 3, (float)y + 8}, {(float)x + 7, (float)y + 13}, 3, green);
            DrawLineEx({(float)x + 7, (float)y + 13}, {(float)x + 14, (float)y + 2}, 3, green);
        }
        DrawText(steps[i], x + 26, y, 17, done ? Color{120, 140, 135, 255} : TEXT);
    }
    Color warn = {255, 200, 90, 255};
    DrawText("Evita su linterna. Si te ve, te ataca (2 de daño por golpe)", (int)r.x + 14, (int)(r.y + r.height - 50), 16, warn);
    DrawText("Si caminas de pie cerca, oye tus pasos", (int)r.x + 14, (int)(r.y + r.height - 28), 16, warn);
}

} // namespace

void drawHUD(const Game& g) {
    if (g.screen == Screen::Title) return;
    const Player& p = g.player;
    const int W = cfg::SCREEN_W, H = cfg::SCREEN_H;

    // --- Abajo a la izquierda: arma, VIDA y ESTADO ---
    Rectangle bl = {16, (float)H - 96, 370, 80};
    panel(bl);
    Rectangle gunBox = {bl.x + 10, bl.y + 10, 74, 60};
    DrawRectangleRoundedLinesEx(gunBox, 0.15f, 4, 1.5f, PANEL_BORDER);
    drawGunIcon({gunBox.x + 8, gunBox.y + 8, gunBox.width - 16, gunBox.height - 16}, {170, 200, 195, 255});

    int lx = (int)bl.x + 96, ly = (int)bl.y + 10;
    DrawText("VIDA", lx, ly, 14, LABEL);
    // Barra roja dividida en segmentos (uno por punto de vida)
    const int segs = cfg::PLAYER_MAX_HP, barW = 190, gap = 2;
    float segW = (barW - gap * (segs - 1)) / (float)segs;
    for (int i = 0; i < segs; i++) {
        Color c = (i < p.hp) ? Color{225, 45, 45, 255} : Color{55, 20, 22, 255};
        DrawRectangleRec({lx + i * (segW + gap), (float)ly + 18, segW, 14}, c);
    }
    DrawText(TextFormat("%d / %d", p.hp, cfg::PLAYER_MAX_HP), lx + barW + 10, ly + 15, 18, TEXT);

    Color sc;
    const char* st = stealthText(g, sc);
    DrawText("ESTADO", lx, ly + 42, 14, LABEL);
    int dotX = lx + MeasureText("ESTADO", 14) + 14;
    DrawCircle(dotX, ly + 49, 5, sc);
    DrawText(st, dotX + 10, ly + 41, 16, sc);

    // --- Arriba al centro: tiempo ---
    Rectangle tc = {W / 2.0f - 90, 10, 180, 52};
    panel(tc);
    centeredText("TIEMPO", W / 2, 16, 12, LABEL);
    int minutes = (int)g.levelTime / 60;
    float seconds = g.levelTime - minutes * 60;
    centeredText(TextFormat("%02d:%04.1f", minutes, seconds), W / 2, 31, 24, TEXT);

    // --- Barra del jefe (debajo del tiempo, solo si está vivo) ---
    int bi = bossIndex(g);
    if (bi >= 0 && g.enemies[bi].alive) {
        const Enemy& boss = g.enemies[bi];
        Rectangle bb = {W / 2.0f - 250, 68, 500, 46};
        panel(bb);
        centeredText(TextFormat("%s  -  JEFE", cfg::BOSS_NAME), W / 2, (int)bb.y + 6, 14, {235, 195, 90, 255});
        Rectangle bar = {bb.x + 16, bb.y + 25, 400, 12};
        DrawRectangleRec(bar, {50, 10, 12, 255});
        DrawRectangleRec({bar.x, bar.y, bar.width * boss.hp / cfg::BOSS_HP, bar.height}, {215, 35, 35, 255});
        DrawRectangleLinesEx(bar, 1, {225, 185, 70, 255});
        DrawText(TextFormat("%d / %d", boss.hp, cfg::BOSS_HP), (int)(bar.x + bar.width + 12), (int)bar.y - 2, 16, TEXT);
    }

    // --- Arriba a la derecha: nivel, enemigos y llave ---
    int alive = 0, total = 0;
    for (const Enemy& e : g.enemies) {
        if (e.isBoss) continue;
        total++;
        if (e.alive) alive++;
    }
    Rectangle tr = {(float)W - 262, 10, 246, 94};
    panel(tr);
    int rx = (int)tr.x + 14;
    DrawText(TextFormat("NIVEL %d / %d", g.levelIndex + 1, (int)LEVELS.size()), rx, 18, 20, TEXT);
    DrawText(TextFormat("ENEMIGOS %d / %d%s", alive, total,
                        (bi >= 0 && g.enemies[bi].alive) ? " + JEFE" : ""), rx, 46, 16, TEXT);
    DrawText("LLAVE", rx, 74, 16, LABEL);
    drawKeyShape({(float)rx + 80, 82}, 1.0f, g.key.carried ? Color{255, 205, 60, 255} : Color{90, 100, 100, 255});

    if (g.levelIndex == 0) drawTutorial(g);

    // --- Aviso temporal ---
    if (g.messageTimer > 0) {
        int w = MeasureText(g.message.c_str(), 26);
        float alpha = std::fmin(1.0f, g.messageTimer / 0.3f);
        Rectangle m = {W / 2.0f - w / 2.0f - 20, 170, (float)w + 40, 44};
        DrawRectangleRounded(m, 0.3f, 6, Fade(PANEL_BG, alpha));
        centeredText(g.message.c_str(), W / 2, 179, 26, Fade(TEXT, alpha));
    }

    // Mira en el mouse
    if (g.screen == Screen::Playing) drawCrosshair(GetMousePosition());
}

void drawScreens(const Game& g) {
    const int W = cfg::SCREEN_W, H = cfg::SCREEN_H;
    auto overlay = [&](const char* title, Color titleColor, const char* line1, const char* line2) {
        DrawRectangle(0, 0, W, H, Fade({2, 6, 8, 255}, 0.7f));
        Rectangle r = {W / 2.0f - 330, H / 2.0f - 120, 660, 230};
        panel(r);
        centeredText(title, W / 2, (int)r.y + 36, 56, titleColor);
        centeredText(line1, W / 2, (int)r.y + 120, 24, TEXT);
        centeredText(line2, W / 2, (int)r.y + 165, 20, LABEL);
    };

    switch (g.screen) {
    case Screen::Title: {
        drawBackground(g.camera);
        DrawRectangle(0, 0, W, H, Fade({2, 6, 8, 255}, 0.45f));
        // Dos soldados de adorno
        float t = (float)GetTime();
        drawSoldier(playerStyle(), {W * 0.12f, H * 0.8f}, 3.0f, 1, -0.35f, 0, false, false, false);
        drawSoldier(guardStyle(), {W * 0.88f, H * 0.8f}, 3.0f, -1, PI + 0.35f, 0, false, false, false);
        // Título con brillo (se dibuja varias veces desplazado y transparente)
        const char* title = "SOMBRA Y LLAVE";
        float glow = 0.5f + 0.5f * std::sin(t * 2);
        for (int i = 1; i <= 3; i++)
            centeredText(title, W / 2 + i * 2, 150 + i * 2, 78, Fade({40, 160, 150, 255}, 0.15f * glow));
        centeredText(title, W / 2, 150, 78, {130, 235, 215, 255});

        Rectangle r = {W / 2.0f - 300, 290, 600, 150};
        panel(r);
        centeredText("A / D moverse     W / Espacio saltar     S agacharse", W / 2, 312, 20, TEXT);
        centeredText("Mouse apuntar     Click disparar     E abatir", W / 2, 346, 20, TEXT);
        centeredText("R reiniciar nivel", W / 2, 380, 20, TEXT);
        centeredText("Pulsa ENTER para empezar", W / 2, 490, 28, Fade(TEXT, 0.6f + 0.4f * std::sin(t * 4)));
        break;
    }
    case Screen::Dead:
        overlay("TE ABATIERON", {235, 55, 50, 255}, "Pulsa ENTER o R para reintentar el nivel", "");
        break;
    case Screen::LevelComplete:
        overlay("NIVEL COMPLETADO", {90, 225, 130, 255}, TextFormat("Tiempo: %.1f s", g.levelTime),
                g.levelIndex + 1 < (int)LEVELS.size() ? "Pulsa ENTER para el siguiente nivel"
                                                      : "Pulsa ENTER para terminar");
        break;
    case Screen::Victory:
        overlay("¡VICTORIA!", {255, 205, 60, 255}, "Derrotaste al jefe y escapaste de la base",
                "Pulsa ENTER para volver al inicio");
        break;
    case Screen::Playing:
        break;
    }
}
