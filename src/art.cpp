// art.cpp — arte vectorial plano con contorno oscuro, todo con figuras de raylib.
#include "art.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include "config.h"
#include "level.h"
#include "raymath.h"

using cfg::TILE;

namespace {

const Color OUTLINE   = {10, 14, 16, 255};    // contorno oscuro de los personajes
const Color HAZARD_Y  = {225, 180, 40, 255};  // franjas de peligro: amarillo...
const Color HAZARD_K  = {22, 22, 20, 255};    // ...y negro

// Número pseudoaleatorio estable a partir de un entero (siempre da lo mismo para el mismo i).
// Sirve para que la decoración "al azar" no cambie de un frame a otro.
float hash01(int i) {
    unsigned int x = (unsigned int)i * 374761393u + 668265263u;
    x = (x ^ (x >> 13)) * 1274126177u;
    return (float)((x ^ (x >> 16)) & 0xFFFF) / 65535.0f;
}

Color brighten(Color c, float k) {
    return {(unsigned char)std::min(255.0f, c.r * k), (unsigned char)std::min(255.0f, c.g * k),
            (unsigned char)std::min(255.0f, c.b * k), c.a};
}

// raylib dibuja triángulos solo si los vértices van en sentido antihorario.
// Este ayudante los ordena solo, así no hay que pensarlo cada vez.
void tri(Vector2 a, Vector2 b, Vector2 c, Color col) {
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross > 0) std::swap(b, c);
    DrawTriangle(a, b, c, col);
}
void quad(Vector2 a, Vector2 b, Vector2 c, Vector2 d, Color col) {
    tri(a, b, c, col);
    tri(a, c, d, col);
}

// Franja de peligro amarilla y negra en diagonal
void hazardBand(float x, float y, float w, float h) {
    DrawRectangleRec({x, y, w, h}, HAZARD_K);
    const float period = 16, stripe = 8;
    float start = std::floor(x / period) * period - period;
    auto cl = [&](float v) { return Clamp(v, x, x + w); };   // que no se salga de la franja
    for (float sx = start; sx < x + w; sx += period)
        quad({cl(sx), y + h}, {cl(sx + stripe), y + h}, {cl(sx + stripe + h), y}, {cl(sx + h), y}, HAZARD_Y);
}

} // namespace

// ============================================================================
//  Soldados
// ============================================================================

SoldierStyle playerStyle() { return {{60, 115, 200, 255}, {30, 55, 105, 255}, {120, 235, 255, 255}, {200, 210, 220, 255}, false, 24}; }
SoldierStyle guardStyle()  { return {{175, 48, 45, 255},  {90, 22, 25, 255},  {255, 205, 90, 255},  {70, 70, 76, 255},    false, 24}; }
SoldierStyle heavyStyle()  { return {{135, 55, 42, 255},  {66, 28, 22, 255},  {255, 140, 60, 255},  {125, 125, 130, 255}, true,  28}; }
SoldierStyle bossStyle()   { return {{112, 22, 30, 255},  {52, 8, 14, 255},   {255, 70, 45, 255},   {225, 185, 70, 255},  true,  26}; }

void drawSoldier(const SoldierStyle& st, Vector2 feet, float s, int facing, float aim,
                 float walkTime, bool crouching, bool inAir, bool flash) {
    const float f = (float)facing;
    const float off = crouching ? 20.0f : 0.0f;   // agachado, el cuerpo baja 20 px (escalados)
    Color armor = flash ? WHITE : st.armor;
    Color dark  = flash ? Color{220, 220, 220, 255} : st.armorDark;
    Color trim  = flash ? WHITE : st.trim;

    // Coordenadas "locales": x hacia delante, y hacia arriba en negativo, origen en los pies.
    // 'upper' indica si la pieza pertenece a la parte de arriba (que baja al agacharse).
    auto P = [&](float lx, float ly, bool upper) {
        return Vector2{feet.x + f * lx * s, feet.y + (ly + (upper ? off : 0)) * s};
    };
    // Pieza rectangular con contorno oscuro
    auto part = [&](float lx0, float ly0, float lx1, float ly1, Color c, float round, bool upper) {
        Vector2 a = P(lx0, ly0, upper), b = P(lx1, ly1, upper);
        Rectangle r = {std::min(a.x, b.x), a.y, std::fabs(b.x - a.x), b.y - a.y};
        DrawRectangleRounded({r.x - 2, r.y - 2, r.width + 4, r.height + 4}, round, 6, OUTLINE);
        DrawRectangleRounded(r, round, 6, c);
    };
    // Extremidad: línea gruesa con puntas redondeadas y contorno
    auto limb = [&](Vector2 a, Vector2 b, float w, Color c) {
        float wo = w * s + 4;
        DrawLineEx(a, b, wo, OUTLINE);
        DrawCircleV(a, wo / 2, OUTLINE);
        DrawCircleV(b, wo / 2, OUTLINE);
        DrawLineEx(a, b, w * s, c);
        DrawCircleV(a, w * s / 2, c);
        DrawCircleV(b, w * s / 2, c);
    };

    // --- Piernas (la de atrás más oscura) ---
    float swing = inAir ? 0.35f : std::sin(walkTime * 14.0f) * 0.5f;
    for (int leg = -1; leg <= 1; leg += 2) {
        Color c = (leg < 0) ? dark : armor;
        Vector2 hip, knee, foot;
        if (crouching) {
            hip  = P(leg * 2.0f, -16, false);
            knee = P(leg * 2.0f + 10, -10, false);
            foot = P(leg * 2.0f + 2, -4, false);
        } else {
            float a = swing * leg;
            hip  = P(leg * 2.0f, -24, false);
            knee = P(leg * 2.0f + std::sin(a) * 10 + 2, -13, false);
            foot = P(leg * 2.0f + std::sin(a) * 18, -4 + (inAir && leg > 0 ? -5.0f : 0.0f), false);
        }
        limb(hip, knee, 8, c);
        limb(knee, foot, 7, c);
        // Bota grande
        float bx = (foot.x - feet.x) / (f * s);   // volver a coordenada local
        float by = (foot.y - feet.y) / s;
        part(bx - 5, by - 3, bx + 9, by + 4, (leg < 0) ? OUTLINE : dark, 0.4f, false);
    }

    // --- Cuerpo ---
    part(-15, -46, -8, -27, dark, 0.3f, true);              // mochila
    part(-9, -46, 9, -22, armor, 0.35f, true);              // torso
    part(-3, -44, 8, -33, brighten(armor, 1.25f), 0.3f, true); // placa del pecho
    part(-9, -26, 9, -22, dark, 0.2f, true);                // cinturón
    if (st.bulky) part(-9, -38, 9, -35, trim, 0.1f, true);  // franja (dorada en el jefe)

    // --- Casco con visor ---
    part(-8, -59, 9, -45, armor, 0.5f, true);
    part(-8, -59, 4, -55, dark, 0.4f, true);                // cresta
    part(1, -53, 11, -47, st.visor, 0.4f, true);            // visor (brilla)
    if (st.bulky) part(-10, -50, -6, -44, trim, 0.3f, true); // protector lateral

    // --- Brazo de atrás + arma + brazo de delante ---
    Vector2 shoulder = P(0, -40, true);
    Vector2 dir = {std::cos(aim), std::sin(aim)};
    limb(P(-4, -38, true), {shoulder.x + dir.x * 16 * s, shoulder.y + dir.y * 16 * s}, 6, dark);

    float len = st.gunLength * s, thick = (st.bulky ? 8.0f : 6.0f) * s;
    Vector2 gunStart = {shoulder.x + dir.x * 6 * s, shoulder.y + dir.y * 6 * s};
    float deg = aim * RAD2DEG;
    DrawRectanglePro({gunStart.x - dir.x * 2, gunStart.y - dir.y * 2, len + 4, thick + 4}, {0, (thick + 4) / 2}, deg, OUTLINE);
    DrawRectanglePro({gunStart.x, gunStart.y, len, thick}, {0, thick / 2}, deg, {50, 54, 58, 255});
    DrawRectanglePro({gunStart.x + dir.x * len * 0.55f, gunStart.y + dir.y * len * 0.55f, len * 0.45f, thick * 0.45f},
                     {0, thick * 0.225f}, deg, {90, 96, 100, 255});   // cañón
    limb(shoulder, {shoulder.x + dir.x * 10 * s, shoulder.y + dir.y * 10 * s}, 7, armor);

    // Hombrera (encima del brazo)
    if (st.bulky) {
        part(-7, -49, 9, -36, dark, 0.4f, true);
        part(-5, -48, 7, -45, trim, 0.3f, true);
    } else {
        part(-6, -47, 7, -38, dark, 0.45f, true);
    }
}

// ============================================================================
//  Escenario
// ============================================================================

Rectangle cameraView(const Camera2D& cam) {
    return {cam.target.x - cam.offset.x / cam.zoom, cam.target.y - cam.offset.y / cam.zoom,
            cfg::SCREEN_W / cam.zoom, cfg::SCREEN_H / cam.zoom};
}

void drawBackground(const Camera2D& cam) {
    const int W = cfg::SCREEN_W, H = cfg::SCREEN_H;
    DrawRectangleGradientV(0, 0, W, H, {12, 24, 27, 255}, {22, 38, 38, 255});

    // Capa lejana (se mueve al 15 %): rocas
    float px = cam.target.x * 0.15f, py = (cam.target.y - H / 2.0f) * 0.1f;
    float base = H * 0.78f - py;
    Color rock = {18, 33, 34, 255};
    int first = (int)std::floor((px - 300) / 160);
    for (int i = first; i < first + W / 160 + 5; i++) {
        float x = i * 160 - px;
        float peak = 80 + hash01(i) * 150;
        tri({x - 130, base}, {x + 30 * (hash01(i + 99) - 0.5f) * 4, base - peak}, {x + 150, base}, rock);
    }
    DrawRectangle(0, (int)base, W, H, rock);

    // Capa media (se mueve al 35 %): siluetas de maquinaria
    float mx = cam.target.x * 0.35f, my = (cam.target.y - H / 2.0f) * 0.25f;
    float ground = H * 0.9f - my;
    Color mach = {25, 42, 42, 255};
    int firstM = (int)std::floor((mx - 400) / 260);
    for (int i = firstM; i < firstM + W / 260 + 4; i++) {
        float x = i * 260 - mx;
        int type = (int)(hash01(i * 7 + 3) * 3);
        if (type == 0) {           // tanque
            float th = 120 + hash01(i) * 80;
            DrawRectangleRounded({x, ground - th, 110, th}, 0.2f, 6, mach);
            DrawCircleV({x + 55, ground - th}, 55, mach);
            DrawRectangle((int)x + 105, (int)(ground - th * 0.6f), 70, 10, mach);   // tubería
        } else if (type == 1) {    // torre con celosía
            float th = 260 + hash01(i) * 120;
            DrawRectangle((int)x + 20, (int)(ground - th), 8, (int)th, mach);
            DrawRectangle((int)x + 52, (int)(ground - th), 8, (int)th, mach);
            for (float y = ground - th; y < ground; y += 30) {
                DrawLineEx({x + 24, y}, {x + 56, y + 30}, 3, mach);
                DrawLineEx({x + 56, y}, {x + 24, y + 30}, 3, mach);
            }
            DrawRectangle((int)x, (int)(ground - th - 40), 80, 44, mach);
        } else {                   // chimenea
            float th = 200 + hash01(i) * 100;
            DrawRectangle((int)x + 30, (int)(ground - th), 44, (int)th, mach);
            DrawRectangle((int)x + 24, (int)(ground - th), 56, 14, mach);
        }
    }
    DrawRectangle(0, (int)ground, W, H, mach);
}

void drawLevelDecor(const Level& level, Rectangle view, float time) {
    int tx0 = std::max(0, (int)(view.x / TILE) - 2), tx1 = std::min(level.width() - 1, (int)((view.x + view.width) / TILE) + 2);
    float top = 0, bottom = level.pixelHeight();

    // Vigas verticales de fondo
    Color girder = {28, 44, 44, 255};
    for (int tx = tx0; tx <= tx1; tx++) {
        if (tx % 10 != 3) continue;
        float x = tx * TILE + 10;
        DrawRectangle((int)x, (int)top, 5, (int)bottom, girder);
        DrawRectangle((int)x + 26, (int)top, 5, (int)bottom, girder);
        for (float y = top; y < bottom; y += 36) {
            DrawLineEx({x + 4, y}, {x + 27, y + 36}, 2, girder);
            DrawLineEx({x + 27, y}, {x + 4, y + 36}, 2, girder);
        }
    }

    // Tuberías horizontales con bridas
    Color pipe = {34, 54, 52, 255}, flange = {44, 66, 63, 255};
    float pipeYs[2] = {TILE * 2.4f, level.pixelHeight() - TILE * 3.3f};
    for (float py : pipeYs) {
        DrawRectangle((int)view.x - 10, (int)py, (int)view.width + 20, 12, pipe);
        DrawRectangle((int)view.x - 10, (int)py + 2, (int)view.width + 20, 2, flange);
        for (int tx = tx0; tx <= tx1; tx++)
            if (tx % 4 == 0) DrawRectangle(tx * (int)TILE, (int)py - 3, 8, 18, flange);
    }

    // Cables colgando entre lámparas vecinas
    std::vector<Vector2> lamps = level.lamps;
    std::sort(lamps.begin(), lamps.end(), [](Vector2 a, Vector2 b) { return a.x < b.x; });
    for (size_t i = 0; i + 1 < lamps.size(); i++) {
        Vector2 a = lamps[i], b = lamps[i + 1];
        if (std::fabs(a.y - b.y) > TILE || b.x - a.x > TILE * 22) continue;
        if (b.x < view.x - 50 || a.x > view.x + view.width + 50) continue;
        Vector2 mid = {(a.x + b.x) / 2, (a.y + b.y) / 2 + 60};
        DrawSplineSegmentBezierQuadratic({a.x, a.y - 6}, mid, {b.x, b.y - 6}, 2, {16, 24, 24, 255});
    }

    // Torretas decorativas colgando de techos (cada cierto número de bloques)
    for (int tx = tx0; tx <= tx1; tx++) {
        for (int ty = 0; ty < level.height() - 2; ty++) {
            if (!level.isSolid(tx, ty) || level.isSolid(tx, ty + 1) || level.tileAt(tx, ty + 1) != '.') continue;
            if (hash01(tx * 31 + ty * 17) > 0.06f) continue;
            float cx = tx * TILE + TILE / 2, cy = (ty + 1) * TILE;
            DrawRectangle((int)cx - 6, (int)cy, 12, 8, {40, 50, 52, 255});
            DrawCircleSector({cx, cy + 8}, 13, 0, 180, 12, {52, 64, 66, 255});
            float a = PI / 2 + std::sin(time * 0.7f + tx) * 0.9f;      // gira despacio, vigilando
            DrawLineEx({cx, cy + 14}, {cx + std::cos(a) * 22, cy + 14 + std::sin(a) * 22}, 5, {30, 36, 38, 255});
            DrawCircleV({cx + 6, cy + 12}, 2, {255, 60, 40, 255});   // lucecita roja
        }
    }

    // Lámparas de emergencia: soporte, carcasa y bombilla que parpadea suave
    for (Vector2 l : level.lamps) {
        if (l.x < view.x - 80 || l.x > view.x + view.width + 80) continue;
        float pulse = 0.75f + 0.25f * std::sin(time * 3 + l.x);
        DrawCircleGradient(l, 90, Fade({255, 120, 50, 255}, 0.18f * pulse), Fade({255, 120, 50, 255}, 0));
        DrawRectangle((int)l.x - 2, (int)l.y - 24, 4, 14, {40, 48, 50, 255});
        DrawRectangleRounded({l.x - 10, l.y - 10, 20, 12}, 0.3f, 4, {44, 52, 54, 255});
        DrawCircleV({l.x, l.y + 3}, 5, {255, (unsigned char)(120 + 60 * pulse), 50, 255});
    }
}

void drawLevelTiles(const Level& level, Rectangle view) {
    int tx0 = std::max(0, (int)(view.x / TILE) - 1), tx1 = std::min(level.width() - 1, (int)((view.x + view.width) / TILE) + 1);
    int ty0 = std::max(0, (int)(view.y / TILE) - 1), ty1 = std::min(level.height() - 1, (int)((view.y + view.height) / TILE) + 1);

    for (int ty = ty0; ty <= ty1; ty++) {
        for (int tx = tx0; tx <= tx1; tx++) {
            char c = level.tileAt(tx, ty);
            float px = tx * TILE, py = ty * TILE;

            if (c == '#') {
                bool up = level.isSolid(tx, ty - 1), down = level.isSolid(tx, ty + 1);
                bool left = level.isSolid(tx - 1, ty), right = level.isSolid(tx + 1, ty);
                bool deep = up && down && left && right;   // bloque "por dentro" de una pared
                DrawRectangle((int)px, (int)py, (int)TILE, (int)TILE, deep ? Color{30, 42, 42, 255} : Color{40, 56, 54, 255});
                if (deep) {
                    DrawRectangleLines((int)px + 6, (int)py + 6, (int)TILE - 12, (int)TILE - 12, {36, 50, 49, 255});
                    continue;
                }
                DrawRectangle((int)px + 3, (int)py + 3, (int)TILE - 6, (int)TILE - 6, {49, 67, 64, 255});
                if (!up) {   // superficie donde se pisa: franja de peligro y borde brillante
                    hazardBand(px, py, TILE, 8);
                    DrawRectangle((int)px, (int)py + 8, (int)TILE, 2, {100, 122, 112, 255});
                }
                if (!down)  DrawRectangle((int)px, (int)py + (int)TILE - 4, (int)TILE, 4, {26, 36, 35, 255});
                if (!left)  DrawRectangle((int)px, (int)py, 3, (int)TILE, {16, 22, 22, 255});
                if (!right) DrawRectangle((int)px + (int)TILE - 3, (int)py, 3, (int)TILE, {16, 22, 22, 255});
                // Tornillos
                float by = up ? py + 8 : py + 16;
                DrawCircleV({px + 8, by}, 2.5f, {92, 110, 102, 255});
                DrawCircleV({px + TILE - 8, by}, 2.5f, {92, 110, 102, 255});
                if (hash01(tx * 7 + ty * 13) < 0.18f) {   // de vez en cuando un tornillo grande
                    Vector2 b = {px + TILE / 2, py + TILE / 2 + 4};
                    DrawCircleV(b, 6, {28, 38, 37, 255});
                    DrawCircleV(b, 5, {96, 114, 106, 255});
                    DrawLineEx({b.x - 3, b.y}, {b.x + 3, b.y}, 2, {40, 52, 50, 255});
                }
            } else if (c == 'B') {   // caja militar
                Rectangle r = {px + 2, py + 2, TILE - 4, TILE - 4};
                DrawRectangleRec(r, {72, 76, 52, 255});
                DrawRectangleRec({r.x + 4, r.y + 4, r.width - 8, r.height - 8}, {86, 90, 62, 255});
                DrawLineEx({r.x + 5, r.y + 5}, {r.x + r.width - 5, r.y + r.height - 5}, 4, {62, 64, 44, 255});
                DrawLineEx({r.x + r.width - 5, r.y + 5}, {r.x + 5, r.y + r.height - 5}, 4, {62, 64, 44, 255});
                DrawRectangleLinesEx(r, 2, {28, 30, 20, 255});
                DrawRectangle((int)r.x + 6, (int)r.y + 6, 10, 5, {200, 170, 60, 255});   // etiqueta
            } else if (c == '=') {   // puente: plataforma con baranda y vigas debajo
                Color rail = {64, 82, 78, 255};
                if (level.tileAt(tx, ty - 1) == '.') {
                    DrawRectangle((int)px + 4, (int)py - 18, 3, 18, rail);
                    DrawRectangle((int)px + 28, (int)py - 18, 3, 18, rail);
                    DrawRectangle((int)px, (int)py - 18, (int)TILE, 3, rail);
                    DrawRectangle((int)px, (int)py - 9, (int)TILE, 2, rail);
                }
                DrawRectangle((int)px, (int)py, (int)TILE, 11, {62, 80, 76, 255});
                hazardBand(px, py, TILE, 4);
                Color truss = {44, 58, 56, 255};
                DrawLineEx({px, py + 11}, {px + TILE / 2, py + 24}, 3, truss);
                DrawLineEx({px + TILE / 2, py + 24}, {px + TILE, py + 11}, 3, truss);
                DrawLineEx({px, py + 24}, {px + TILE, py + 24}, 3, truss);
            }
        }
    }
}

void drawDoor(Rectangle d, bool unlocked, float time) {
    Color light = unlocked ? Color{60, 230, 110, 255} : Color{235, 50, 45, 255};
    float pulse = 0.7f + 0.3f * std::sin(time * 4);
    // Resplandor del color de la puerta
    DrawCircleGradient({d.x + d.width / 2, d.y + d.height / 2}, 80, Fade(light, 0.22f * pulse), Fade(light, 0));
    // Marco
    Rectangle frame = {d.x - 8, d.y - 12, d.width + 16, d.height + 12};
    DrawRectangleRec(frame, {30, 40, 40, 255});
    DrawRectangleLinesEx(frame, 2, {12, 18, 18, 255});
    hazardBand(frame.x, frame.y, frame.width, 6);
    // Hoja de la puerta con lamas
    DrawRectangleRec(d, {50, 58, 62, 255});
    for (float y = d.y + 8; y < d.y + d.height - 4; y += 10)
        DrawRectangle((int)d.x + 4, (int)y, (int)d.width - 8, 3, {38, 44, 48, 255});
    DrawRectangle((int)(d.x + d.width / 2 - 1), (int)d.y, 2, (int)d.height, {24, 28, 30, 255});
    // Luz de estado y candado
    DrawRectangle((int)d.x + 6, (int)d.y - 4, (int)d.width - 12, 4, Fade(light, pulse));
    Vector2 lock = {d.x + d.width / 2, d.y + d.height * 0.45f};
    DrawRectangleRounded({lock.x - 8, lock.y - 2, 16, 13}, 0.3f, 4, {24, 28, 30, 255});
    DrawRing({lock.x, lock.y - 2}, 4, 6, 180, 360, 10, {24, 28, 30, 255});
    DrawCircleV({lock.x, lock.y + 4}, 3, light);
}

void drawKeyShape(Vector2 c, float s, Color col) {
    Color dark = {(unsigned char)(col.r * 0.55f), (unsigned char)(col.g * 0.55f), (unsigned char)(col.b * 0.55f), col.a};
    DrawRing(c, 4 * s, 9 * s, 0, 360, 20, dark);
    DrawRing(c, 4.5f * s, 8 * s, 0, 360, 20, col);
    DrawRectangleRec({c.x + 7 * s, c.y - 2.5f * s, 14 * s, 5 * s}, col);
    DrawRectangleRec({c.x + 15 * s, c.y + 2 * s, 3 * s, 5 * s}, col);
    DrawRectangleRec({c.x + 19 * s, c.y + 2 * s, 2.5f * s, 4 * s}, col);
}

void drawGunIcon(Rectangle a, Color col) {
    float x = a.x, y = a.y + a.height * 0.3f, w = a.width, h = a.height;
    DrawRectangleRounded({x + w * 0.05f, y, w * 0.62f, h * 0.22f}, 0.3f, 4, col);           // cuerpo
    DrawRectangleRec({x + w * 0.62f, y + h * 0.04f, w * 0.33f, h * 0.1f}, col);              // cañón
    DrawRectangleRec({x + w * 0.12f, y + h * 0.2f, w * 0.12f, h * 0.32f}, col);              // empuñadura
    DrawRectangleRec({x + w * 0.34f, y + h * 0.2f, w * 0.1f, h * 0.26f}, col);               // cargador
}

void drawCrosshair(Vector2 p) {
    Color c = {255, 215, 70, 255};
    DrawRing(p, 8, 10, 0, 360, 24, c);
    DrawLineEx({p.x - 16, p.y}, {p.x - 11, p.y}, 2, c);
    DrawLineEx({p.x + 11, p.y}, {p.x + 16, p.y}, 2, c);
    DrawLineEx({p.x, p.y - 16}, {p.x, p.y - 11}, 2, c);
    DrawLineEx({p.x, p.y + 11}, {p.x, p.y + 16}, 2, c);
    DrawCircleV(p, 1.5f, c);
}
