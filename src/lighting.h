// lighting.h — the stage's darkness and the lights that "cut" through it.
//
// How it works:
//   1) We paint an almost opaque dark layer on a screen-sized texture.
//   2) We draw the lights on top with a special blend mode that SUBTRACTS opacity:
//      wherever there is light, the dark layer becomes transparent.
//   3) We draw that texture on top of the game.
#pragma once
#include <vector>
#include "raylib.h"

class Lighting {
public:
    void init(int width, int height);
    void unload();

    // Lights are drawn between begin() and end(), in world coordinates
    void begin(const Camera2D& cam, float darkness);
    void end();

    // Round light that fades towards the edge. 'strength' 0..1
    void circle(Vector2 center, float radius, float strength);
    // Cone-shaped light: 'origin' plus the edge points already clipped by walls
    void cone(Vector2 origin, const std::vector<Vector2>& points, float range, float strength);

    void draw() const;   // draws the darkness layer over the screen

private:
    RenderTexture2D target{};
};

// Draws a colored cone that fades with distance (used to tint the flashlights)
void drawConeGradient(Vector2 origin, const std::vector<Vector2>& points, float range, Color color);
