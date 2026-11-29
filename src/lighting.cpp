// lighting.cpp — implementación de la oscuridad con RenderTexture y mezcla personalizada.
#include "lighting.h"
#include <cmath>
#include "config.h"
#include "rlgl.h"

void Lighting::init(int width, int height) { target = LoadRenderTexture(width, height); }
void Lighting::unload() { UnloadRenderTexture(target); }

void Lighting::begin(const Camera2D& cam, float darkness) {
    BeginTextureMode(target);
    ClearBackground({cfg::DARKNESS_RGB[0], cfg::DARKNESS_RGB[1], cfg::DARKNESS_RGB[2],
                     (unsigned char)(darkness * 255)});
    BeginMode2D(cam);
    // Mezcla: resultado = destino * (1 - alfa de la luz).  La luz "borra" la oscuridad.
    rlSetBlendFactors(RL_ZERO, RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM);
}

void Lighting::end() {
    EndBlendMode();
    EndMode2D();
    EndTextureMode();
}

void Lighting::circle(Vector2 c, float radius, float strength) {
    DrawCircleGradient(c, radius, {255, 255, 255, (unsigned char)(strength * 255)}, {255, 255, 255, 0});
}

void Lighting::cone(Vector2 origin, const std::vector<Vector2>& points, float range, float strength) {
    drawConeGradient(origin, points, range, {255, 255, 255, (unsigned char)(strength * 255)});
}

void Lighting::draw() const {
    // Las RenderTexture de OpenGL están "al revés" en vertical: por eso la altura negativa
    Rectangle src = {0, 0, (float)target.texture.width, -(float)target.texture.height};
    DrawTextureRec(target.texture, src, {0, 0}, WHITE);
}

void drawConeGradient(Vector2 origin, const std::vector<Vector2>& pts, float range, Color color) {
    if (pts.size() < 2) return;
    // Usamos rlgl directamente para poner un color distinto en cada vértice:
    // en el origen la luz es fuerte y se apaga hacia el final del alcance.
    rlDisableBackfaceCulling();   // así no importa el orden de los vértices
    rlBegin(RL_TRIANGLES);
    for (size_t i = 0; i + 1 < pts.size(); i++) {
        Vector2 a = pts[i], b = pts[i + 1];
        float fa = 1.0f - std::fmin(std::hypot(a.x - origin.x, a.y - origin.y) / range, 1.0f);
        float fb = 1.0f - std::fmin(std::hypot(b.x - origin.x, b.y - origin.y) / range, 1.0f);
        rlColor4ub(color.r, color.g, color.b, color.a);
        rlVertex2f(origin.x, origin.y);
        rlColor4ub(color.r, color.g, color.b, (unsigned char)(color.a * (0.25f + 0.75f * fa)));
        rlVertex2f(a.x, a.y);
        rlColor4ub(color.r, color.g, color.b, (unsigned char)(color.a * (0.25f + 0.75f * fb)));
        rlVertex2f(b.x, b.y);
    }
    rlEnd();
    // raylib junta los dibujos en "lotes" y los envía después. Forzamos el envío ahora,
    // antes de reactivar el culling; si no, los triángulos se descartarían igualmente.
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}
