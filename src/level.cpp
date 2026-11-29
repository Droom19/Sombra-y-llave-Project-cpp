// level.cpp — map loading and collisions against the grid.
#include "level.h"
#include <cmath>
#include "config.h"

using cfg::TILE;

// Converts a pixel coordinate into a tile index
static int toTile(float px) { return (int)std::floor(px / TILE); }

void Level::load(const std::vector<std::string>& map) {
    rows = map;
    h = (int)rows.size();
    w = 0;
    for (const auto& r : rows) if ((int)r.size() > w) w = (int)r.size();
    for (auto& r : rows) r.resize(w, '.');   // make every row the same length

    enemySpawns.clear();
    heavySpawns.clear();
    lamps.clear();
    hasBoss = false;

    // Find the special characters, store their position and leave the tile empty
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            char c = rows[y][x];
            // Characters spawn with their feet at the bottom of their tile
            Vector2 feet = {x * TILE + TILE / 2, (y + 1) * TILE};
            switch (c) {
                case 'P': playerStart = feet; break;
                case 'E': enemySpawns.push_back(feet); break;
                case 'H': heavySpawns.push_back(feet); break;
                case 'X': hasBoss = true; bossSpawn = feet; break;
                case 'D': door = {x * TILE, (y - 1) * TILE, TILE, TILE * 2}; break;  // 'D' marks the bottom part
                case 'L': lamps.push_back({x * TILE + TILE / 2, y * TILE + TILE / 2}); break;
                default: continue;   // normal tile: leave it alone
            }
            rows[y][x] = '.';
        }
    }
}

float Level::pixelWidth()  const { return w * TILE; }
float Level::pixelHeight() const { return h * TILE; }

char Level::tileAt(int tx, int ty) const {
    if (tx < 0 || ty < 0 || tx >= w || ty >= h) return '#';  // the borders are walls
    return rows[ty][tx];
}

bool Level::isSolid(int tx, int ty) const {
    char c = tileAt(tx, ty);
    return c == '#' || c == 'B';   // '#' metal, 'B' box
}

bool Level::isPlatform(int tx, int ty) const { return tileAt(tx, ty) == '='; }

MoveResult Level::moveBox(Rectangle& b, Vector2& v, float dt) const {
    MoveResult r;
    const float eps = 0.01f;

    // 1) X axis: move, and if we end up inside a tile, step back to its edge
    b.x += v.x * dt;
    int ty0 = toTile(b.y), ty1 = toTile(b.y + b.height - eps);
    if (v.x > 0) {
        int tx = toTile(b.x + b.width - eps);
        for (int ty = ty0; ty <= ty1; ty++)
            if (isSolid(tx, ty)) { b.x = tx * TILE - b.width; v.x = 0; r.wall = 1; break; }
    } else if (v.x < 0) {
        int tx = toTile(b.x);
        for (int ty = ty0; ty <= ty1; ty++)
            if (isSolid(tx, ty)) { b.x = (tx + 1) * TILE; v.x = 0; r.wall = -1; break; }
    }

    // 2) Y axis: same thing vertically. '=' platforms only stop you when coming from above.
    float oldBottom = b.y + b.height;
    b.y += v.y * dt;
    int tx0 = toTile(b.x), tx1 = toTile(b.x + b.width - eps);
    if (v.y > 0) {
        int ty = toTile(b.y + b.height - eps);
        for (int tx = tx0; tx <= tx1; tx++) {
            bool platformHit = isPlatform(tx, ty) && oldBottom <= ty * TILE + eps;
            if (isSolid(tx, ty) || platformHit) {
                b.y = ty * TILE - b.height; v.y = 0; r.onGround = true; break;
            }
        }
    } else if (v.y < 0) {
        int ty = toTile(b.y);
        for (int tx = tx0; tx <= tx1; tx++)
            if (isSolid(tx, ty)) { b.y = (ty + 1) * TILE; v.y = 0; r.hitCeiling = true; break; }
    }
    return r;
}

bool Level::touchingWall(const Rectangle& b, int dir) const {
    float x = (dir > 0) ? b.x + b.width + 1.0f : b.x - 1.0f;
    int tx = toTile(x);
    // Only check the middle of the body so we don't "stick" to corners
    int ty0 = toTile(b.y + 6), ty1 = toTile(b.y + b.height - 6);
    for (int ty = ty0; ty <= ty1; ty++)
        if (isSolid(tx, ty)) return true;
    return false;
}

bool Level::overlapsSolid(const Rectangle& b) const {
    int tx0 = toTile(b.x), tx1 = toTile(b.x + b.width - 0.01f);
    int ty0 = toTile(b.y), ty1 = toTile(b.y + b.height - 0.01f);
    for (int ty = ty0; ty <= ty1; ty++)
        for (int tx = tx0; tx <= tx1; tx++)
            if (isSolid(tx, ty)) return true;
    return false;
}

// Raycast with the DDA algorithm: we step from tile edge to tile edge
// (in X or in Y, whichever is closer) until we find a tile that blocks light.
float Level::castRay(Vector2 o, float angle, float maxDist) const {
    float dx = std::cos(angle), dy = std::sin(angle);
    int tx = toTile(o.x), ty = toTile(o.y);
    if (blocksLight(tx, ty)) return 0;

    const float BIG = 1e30f;
    int stepX = dx > 0 ? 1 : -1;
    int stepY = dy > 0 ? 1 : -1;
    // Ray distance needed to cross a whole tile in X / in Y
    float tDeltaX = dx != 0 ? std::fabs(TILE / dx) : BIG;
    float tDeltaY = dy != 0 ? std::fabs(TILE / dy) : BIG;
    // Distance to the first vertical / horizontal edge
    float tMaxX = dx > 0 ? ((tx + 1) * TILE - o.x) / dx : (dx < 0 ? (tx * TILE - o.x) / dx : BIG);
    float tMaxY = dy > 0 ? ((ty + 1) * TILE - o.y) / dy : (dy < 0 ? (ty * TILE - o.y) / dy : BIG);

    while (true) {
        float t;
        if (tMaxX < tMaxY) { t = tMaxX; tMaxX += tDeltaX; tx += stepX; }
        else               { t = tMaxY; tMaxY += tDeltaY; ty += stepY; }
        if (t >= maxDist) return maxDist;
        if (blocksLight(tx, ty)) return t;
    }
}

bool Level::lineOfSight(Vector2 a, Vector2 b) const {
    float dist = std::hypot(b.x - a.x, b.y - a.y);
    float angle = std::atan2(b.y - a.y, b.x - a.x);
    return castRay(a, angle, dist) >= dist - 0.5f;
}

bool Level::groundAt(Vector2 p) const {
    int tx = toTile(p.x), ty = toTile(p.y + 2);
    return isSolid(tx, ty) || isPlatform(tx, ty);
}
