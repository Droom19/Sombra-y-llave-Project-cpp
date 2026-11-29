// level.h — the level: tile grid, collisions and raycasting.
#pragma once
#include <string>
#include <vector>
#include "raylib.h"

// Result of moving a box against the map
struct MoveResult {
    bool onGround   = false;  // landed on the ground (while falling)
    bool hitCeiling = false;  // bumped into the ceiling (while rising)
    int  wall       = 0;      // -1 hit something on the left, +1 on the right, 0 nothing
};

class Level {
public:
    // Loads the map from an array of strings (one character = one tile)
    void load(const std::vector<std::string>& map);

    int   width()  const { return w; }   // in tiles
    int   height() const { return h; }
    float pixelWidth()  const;
    float pixelHeight() const;

    char tileAt(int tx, int ty) const;       // outside the map returns '#'
    bool isSolid(int tx, int ty) const;      // solid tile (cannot be passed through)
    bool isPlatform(int tx, int ty) const;   // platform: can be passed through from below

    // Moves 'box' with velocity 'vel' for 'dt' seconds and pushes it out of the tiles.
    MoveResult moveBox(Rectangle& box, Vector2& vel, float dt) const;
    // Is there a wall right next to the box in that direction (-1 left, +1 right)?
    bool touchingWall(const Rectangle& box, int dir) const;
    // Does the box overlap any solid tile?
    bool overlapsSolid(const Rectangle& box) const;

    // Does this tile block light and sight? (metal and boxes do; thin platforms don't)
    bool blocksLight(int tx, int ty) const { return isSolid(tx, ty); }
    // Casts a ray from 'from' with angle 'angle' (radians). Returns the distance
    // to the first tile that blocks light, or 'maxDist' if it hits nothing.
    float castRay(Vector2 from, float angle, float maxDist) const;
    // Is there a direct line of sight between a and b?
    bool lineOfSight(Vector2 a, Vector2 b) const;
    // Is there ground (tile or platform) right below this point?
    bool groundAt(Vector2 p) const;

    // Things read from the map (positions in pixels; characters use "the feet")
    Vector2 playerStart{0, 0};
    std::vector<Vector2> enemySpawns;   // 'E'
    std::vector<Vector2> heavySpawns;   // 'H' (Heavy with a shotgun)
    bool    hasBoss = false;            // 'X'
    Vector2 bossSpawn{0, 0};
    Rectangle door{0, 0, 0, 0};         // 'D' (the door is 1 tile wide and 2 tall)
    std::vector<Vector2> lamps;         // 'L' emergency lamps (center)

private:
    std::vector<std::string> rows;
    int w = 0, h = 0;
};
