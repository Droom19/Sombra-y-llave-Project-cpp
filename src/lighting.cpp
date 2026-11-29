// lighting.cpp — darkness implemented with a RenderTexture and a custom blend mode.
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
    // Blending: result = destination * (1 - light alpha). The light "erases" the darkness.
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
    // OpenGL RenderTextures are "upside down" vertically: that's why the height is negative
    Rectangle src = {0, 0, (float)target.texture.width, -(float)target.texture.height};
    DrawTextureRec(target.texture, src, {0, 0}, WHITE);
}

void drawConeGradient(Vector2 origin, const std::vector<Vector2>& pts, float range, Color color) {
    if (pts.size() < 2) return;
    // We use rlgl directly to give each vertex a different color:
    // the light is strong at the origin and fades towards the end of the range.
    rlDisableBackfaceCulling();   // this way the vertex order doesn't matter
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
    // raylib groups drawing into "batches" and sends them later. We force the send now,
    // before re-enabling culling; otherwise the triangles would be discarded anyway.
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
}
