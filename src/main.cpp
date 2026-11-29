// main.cpp — entry point, game logic and drawing order.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include "raylib.h"
#include "raymath.h"
#include "art.h"
#include "audio.h"
#include "config.h"
#include "game.h"
#include "hud.h"
#include "levels.h"

static void showMessage(Game& g, const std::string& text) {
    g.message = text;
    g.messageTimer = 2.0f;
}

// Volume of a sound depending on how far it is from the player (distant ones are quieter)
static float volumeAt(const Game& g, Vector2 pos, float base = 1.0f) {
    float d = Vector2Distance(pos, g.player.center());
    return base * Clamp(1.0f - d / 1400.0f, 0.15f, 1.0f);
}

static SoldierStyle styleOf(const Enemy& e) {
    if (e.isBoss)  return bossStyle();
    if (e.isHeavy) return heavyStyle();
    return guardStyle();
}

// Loads level 'index' and gets everything ready to start
static void startLevel(Game& g, int index) {
    g.levelIndex = index;
    g.level.load(*LEVELS[index]);
    g.player.reset(g.level.playerStart);

    // Create the enemies with this level's damage and fire rate. The level 1 one is slower.
    int li = std::min(index, 4);
    g.enemies.clear();
    float speedFactor = (index == 0) ? cfg::ENEMY_SLOW_FACTOR : 1.0f;
    for (Vector2 spawn : g.level.enemySpawns) {
        Enemy e = makeEnemy(spawn, speedFactor);
        e.damage = cfg::ENEMY_DAMAGE[li];
        e.fireInterval = cfg::ENEMY_FIRE_INTERVAL[li];
        g.enemies.push_back(e);
    }
    // The key: on the boss level the boss carries it; otherwise a randomly chosen normal guard.
    // (It's chosen before adding the Heavies so it's always a normal guard.)
    g.key = Key{};
    int normalCount = (int)g.enemies.size();
    for (Vector2 spawn : g.level.heavySpawns) {
        Enemy e = makeHeavy(spawn);
        e.damage = cfg::ENEMY_DAMAGE[li];   // damage of each shotgun pellet
        g.enemies.push_back(e);
    }
    if (g.level.hasBoss) {
        Enemy boss = makeBoss(g.level.bossSpawn);
        boss.hasKey = true;
        g.enemies.push_back(boss);
    } else if (normalCount > 0) {
        g.enemies[GetRandomValue(0, normalCount - 1)].hasKey = true;
    }
    for (bool& done : g.tutorialDone) done = false;

    g.bullets.clear();
    g.fx.clear();
    g.alert = AlertInfo{};
    g.levelTime = 0;
    g.takedownTarget = -1;
    g.messageTimer = 0;
    g.camera.target = g.player.center();
    g.screen = Screen::Playing;
}

// Eliminates enemy 'i'. If it carried the key, it drops it.
static void killEnemy(Game& g, int i) {
    Enemy& e = g.enemies[i];
    e.alive = false;
    g.tutorialDone[3] = true;   // tutorial: "take down"
    g.fx.burst(e.center(), styleOf(e).armor);
    if (e.isBoss) {
        showMessage(g, "Boss defeated!");
        playSound("boss_down");
        g.fx.shake(12);
    } else {
        playSound("enemy_down", volumeAt(g, e.center()));
    }
    if (e.hasKey) {
        e.hasKey = false;
        g.key.onMap = true;
        g.key.box.x = e.center().x - g.key.box.width / 2;
        g.key.box.y = e.center().y - g.key.box.height / 2;
        g.key.vel = {0, -250};   // pops up a little when dropped
        showMessage(g, "It dropped the key!");
    }
}

// Damage to the player with all its effects (floating number, shake, sparks and sound)
static void hurtPlayer(Game& g, int amount, Vector2 from) {
    if (!g.player.takeDamage(amount, from)) return;   // it was invulnerable
    Vector2 c = g.player.center();
    g.fx.text({c.x, g.player.box.y - 10}, TextFormat("-%d", amount), {255, 80, 70, 255});
    g.fx.sparks(c, 8, {140, 210, 255, 255});
    g.fx.shake(7);
    playSound("hurt");
}

// Moves the camera smoothly towards the player without leaving the level bounds
static void updateCamera(Camera2D& cam, const Player& p, const Level& level, float dt) {
    Vector2 goal = p.center();
    // lerp: each frame covers a fraction of the remaining distance
    float t = 1.0f - std::exp(-cfg::CAMERA_LERP * dt);
    cam.target = Vector2Lerp(cam.target, goal, t);

    // Clamp to the level bounds (if the level is smaller than the screen, center it).
    // An extra margin is left at the bottom so the health panel doesn't cover the player.
    float halfW = cfg::SCREEN_W / 2.0f, halfH = cfg::SCREEN_H / 2.0f;
    float lw = level.pixelWidth(), lh = level.pixelHeight() + cfg::CAMERA_BOTTOM_MARGIN;
    cam.target.x = (lw > cfg::SCREEN_W) ? Clamp(cam.target.x, halfW, lw - halfW) : lw / 2;
    cam.target.y = (lh > cfg::SCREEN_H) ? Clamp(cam.target.y, halfH, lh - halfH) : lh / 2;
}

// Which enemy can you take down now? It must be close and not seeing you.
static int findTakedownTarget(const Game& g) {
    Vector2 pc = g.player.center();
    for (int i = 0; i < (int)g.enemies.size(); i++) {
        const Enemy& e = g.enemies[i];
        if (!e.alive || e.state == EnemyState::Chase) continue;
        Vector2 ec = e.center();
        if (std::fabs(ec.x - pc.x) <= cfg::TAKEDOWN_RANGE && std::fabs(ec.y - pc.y) <= 40) return i;
    }
    return -1;
}

static void updatePlaying(Game& g, float dt) {
    g.levelTime += dt;
    PlayerInput in = readPlayerInput(g.camera);
    Player& p = g.player;
    p.update(dt, g.level, in);
    if (IsKeyPressed(KEY_R)) { startLevel(g, g.levelIndex); return; }

    // --- Your shot: it makes noise and nearby enemies go and investigate ---
    if (in.shoot && p.shootCooldown <= 0) {
        g.bullets.push_back(makeBullet(p.gunTip(), p.aimAngle, cfg::PLAYER_BULLET_SPEED, true, 1));
        p.shootCooldown = cfg::PLAYER_FIRE_COOLDOWN;
        p.muzzleTimer = 0.06f;
        makeNoise(g.enemies, g.alert, p.center(), cfg::NOISE_RADIUS);
        playSound("shoot", 0.8f);
        g.tutorialDone[2] = true;   // tutorial: "shoot"
    }
    // Tutorial: "move" and "jump"
    if (std::fabs(p.vel.x) > 20 && p.onGround) g.tutorialDone[0] = true;
    if (in.jumpPressed) g.tutorialDone[1] = true;

    // Footsteps: walking upright makes noise that nearby guards hear (crouched you are silent)
    if (p.onGround && !p.crouching && std::fabs(p.vel.x) > cfg::FOOTSTEP_SPEED)
        makeNoise(g.enemies, g.alert, p.center(), cfg::HEARING_RADIUS);

    // --- Takedown with E (silent) ---
    g.takedownTarget = findTakedownTarget(g);
    if (in.takedown && g.takedownTarget >= 0) {
        if (g.enemies[g.takedownTarget].isBoss) {
            showMessage(g, "You can't take down the boss");
        } else {
            playSound("hit");
            killEnemy(g, g.takedownTarget);
        }
    }

    // --- Enemies: they move and ask to attack ---
    updateEnemies(g.enemies, g.level, p, g.alert, dt);
    bool alertSounded = false;
    for (Enemy& e : g.enemies) {
        if (!e.alive) continue;
        if (e.justSpotted && !alertSounded) {   // a single beep even if several spot you at once
            playSound("alert", 0.7f);
            alertSounded = true;
        }
        if (e.wantsShoot) {
            // They lead their aim: where you will be when the bullet arrives
            Vector2 from = e.gunPos(), to = p.center();
            float travel = Vector2Distance(from, to) / cfg::ENEMY_BULLET_SPEED;
            to.x += p.vel.x * travel * cfg::ENEMY_AIM_LEAD;
            to.y += p.vel.y * travel * cfg::ENEMY_AIM_LEAD;
            float spread = GetRandomValue(-100, 100) / 100.0f * cfg::ENEMY_AIM_SPREAD * DEG2RAD;
            float angle = std::atan2(to.y - from.y, to.x - from.x) + spread;
            if (e.isHeavy) {
                // Shotgun: 3 pellets at once (up, center and down) with short range
                for (int k = -1; k <= 1; k++) {
                    Bullet b = makeBullet(from, angle + k * cfg::SHOTGUN_SPREAD * DEG2RAD,
                                          cfg::ENEMY_BULLET_SPEED, false, e.damage);
                    b.life = cfg::SHOTGUN_RANGE / cfg::ENEMY_BULLET_SPEED;
                    g.bullets.push_back(b);
                }
                playSound("shotgun", volumeAt(g, from));
            } else {
                g.bullets.push_back(makeBullet(from, angle, cfg::ENEMY_BULLET_SPEED, false, e.damage));
                playSound("enemy_shoot", volumeAt(g, from, 0.8f));
            }
            e.muzzleTimer = 0.07f;
        }
        if (e.wantsMelee) {
            playSound("hit");
            hurtPlayer(g, e.damage, e.center());
        }
    }

    // --- Bullets: they hit walls, enemies or you ---
    std::vector<Vector2> wallHits;
    updateBullets(g.bullets, g.level, dt, wallHits);
    for (Vector2 hit : wallHits) {   // sparks when hitting metal
        g.fx.sparks(hit, 6, {255, 205, 120, 255});
        playSound("impact", volumeAt(g, hit, 0.35f));
    }
    for (Bullet& b : g.bullets) {
        if (b.fromPlayer) {
            for (int i = 0; i < (int)g.enemies.size(); i++) {
                Enemy& e = g.enemies[i];
                if (!e.alive || !CheckCollisionPointRec(b.pos, e.box)) continue;
                b.alive = false;
                // Each shot removes PLAYER_SHOT_DAMAGE: guard 1 shot, Heavy 3, boss 5
                e.hp -= cfg::PLAYER_SHOT_DAMAGE;
                e.hurtTimer = 0.15f;
                if (e.isBoss) e.bossAlerted = true;
                g.fx.sparks(b.pos, 8, {255, 230, 150, 255});
                g.fx.text({e.center().x, e.box.y - 12}, TextFormat("-%d", cfg::PLAYER_SHOT_DAMAGE), {255, 220, 90, 255});
                if (e.hp <= 0) killEnemy(g, i);
                else playSound("impact", 0.7f);
                break;
            }
        } else if (CheckCollisionPointRec(b.pos, p.box)) {
            hurtPlayer(g, b.damage, b.pos);
            b.alive = false;
        }
    }

    // --- Dropped key: it falls to the ground and is picked up on touch ---
    if (g.key.onMap) {
        g.key.vel.y = std::fmin(g.key.vel.y + cfg::GRAVITY_DOWN * dt, cfg::MAX_FALL);
        g.level.moveBox(g.key.box, g.key.vel, dt);
        if (CheckCollisionRecs(p.box, g.key.box)) {
            g.key.onMap = false;
            g.key.carried = true;
            g.tutorialDone[4] = true;   // tutorial: "pick up the key"
            showMessage(g, "You have the key! Go to the door");
            playSound("key");
        }
    }

    // --- Door: with the key, the level is complete ---
    if (CheckCollisionRecs(p.box, g.level.door)) {
        if (g.key.carried) {
            g.screen = Screen::LevelComplete;
            playSound("door");
        } else if (g.messageTimer <= 0) {
            showMessage(g, "You need the key");
        }
    }

    if (p.hp <= 0) g.screen = Screen::Dead;
    if (g.messageTimer > 0) g.messageTimer -= dt;
    g.fx.update(dt);
    updateCamera(g.camera, p, g.level, dt);
}

static void updateGame(Game& g, float dt) {
    switch (g.screen) {
    case Screen::Title:
        if (IsKeyPressed(KEY_ENTER)) startLevel(g, 0);
        break;
    case Screen::Playing:
        updatePlaying(g, dt);
        break;
    case Screen::Dead:
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) startLevel(g, g.levelIndex);
        break;
    case Screen::LevelComplete:
        if (IsKeyPressed(KEY_ENTER)) {
            if (g.levelIndex + 1 < (int)LEVELS.size()) startLevel(g, g.levelIndex + 1);
            else g.screen = Screen::Victory;
        }
        break;
    case Screen::Victory:
        if (IsKeyPressed(KEY_ENTER)) g.screen = Screen::Title;
        break;
    }
}

// --- Drawing ------------------------------------------------------------------

static void drawWorld(const Game& g) {
    float time = (float)GetTime();
    Rectangle view = cameraView(g.renderCam);
    drawLevelDecor(g.level, view, time);
    // Metal filler under the level (visible in the margin the camera leaves for the HUD)
    DrawRectangle(0, (int)g.level.pixelHeight(), (int)g.level.pixelWidth(), (int)cfg::CAMERA_BOTTOM_MARGIN + 20, {24, 34, 34, 255});
    drawLevelTiles(g.level, view);
    drawDoor(g.level.door, g.key.carried, time);

    // Key on the ground: it floats a little and glows
    if (g.key.onMap) {
        Vector2 c = {g.key.box.x + g.key.box.width / 2, g.key.box.y + g.key.box.height / 2 - 4 + 3 * std::sin(time * 4)};
        DrawCircleGradient(c, 30, Fade({255, 210, 60, 255}, 0.35f), Fade({255, 210, 60, 255}, 0));
        drawKeyShape({c.x - 8, c.y}, 1.0f, {255, 205, 60, 255});
    }

    // Flashlight cones tinted by state (yellow / orange / red)
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        Color c = coneColor(e);
        c.a = 60;
        drawConeGradient(e.eye(), e.cone, e.visionRange, c);
    }

    // Enemies
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        Vector2 feet = {e.box.x + e.box.width / 2, e.box.y + e.box.height};
        drawSoldier(styleOf(e), feet, e.scale(), e.facing, e.lookAngle, e.animTime, false, false, e.hurtTimer > 0);
        if (e.muzzleTimer > 0) DrawCircleV(e.gunPos(), 7 * e.scale(), {255, 220, 130, 255});
    }

    // Player (blinks while invulnerable)
    const Player& p = g.player;
    bool blinkHidden = p.invulnTimer > 0 && std::fmod(p.invulnTimer, 0.12f) < 0.06f;
    if (!blinkHidden)
        drawSoldier(playerStyle(), p.feet(), 1.0f, p.facing, p.aimAngle, p.animTime, p.crouching, !p.onGround, false);
    if (p.muzzleTimer > 0) DrawCircleV(p.gunTip(), 8, {255, 235, 160, 255});
}

// The lights that cut through the darkness
static void drawLights(Game& g) {
    g.lighting.begin(g.renderCam, cfg::DARKNESS);
    g.lighting.circle(g.player.center(), cfg::PLAYER_LIGHT_RADIUS, 0.95f);   // player's halo
    for (Vector2 lamp : g.level.lamps) g.lighting.circle(lamp, cfg::LAMP_LIGHT_RADIUS, 0.8f);
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        g.lighting.cone(e.eye(), e.cone, e.visionRange, 0.95f);
        if (e.muzzleTimer > 0) g.lighting.circle(e.gunPos(), 120, 0.8f);    // enemy muzzle flash
    }
    Rectangle d = g.level.door;
    g.lighting.circle({d.x + d.width / 2, d.y + d.height / 2}, 100, 0.75f);  // the door glows
    if (g.key.onMap)
        g.lighting.circle({g.key.box.x + 10, g.key.box.y + 10}, 80, 0.85f);  // the key glows
    if (g.player.muzzleTimer > 0) g.lighting.circle(g.player.gunTip(), 150, 0.8f);  // your muzzle flash
    g.lighting.end();
}

// What can be seen even in the dark
static void drawOverDarkness(const Game& g) {
    const Player& p = g.player;
    // Enemy visors (they glow in the dark)
    for (const Enemy& e : g.enemies) {
        if (!e.alive) continue;
        Color eyeColor = (e.state == EnemyState::Chase) ? Color{255, 60, 40, 255} : styleOf(e).visor;
        Vector2 eye = e.eye();
        float s = e.scale();
        DrawCircleGradient(eye, 9 * s, Fade(eyeColor, 0.45f), Fade(eyeColor, 0));
        DrawRectangleRec({e.facing > 0 ? eye.x - 4 * s : eye.x - 5 * s, eye.y - 2 * s, 9 * s, 3 * s}, eyeColor);
        // Dashed red aiming line while it sees you
        if (e.state == EnemyState::Chase && e.seesPlayer)
            DrawLineDashed(e.gunPos(), p.center(), 6, 6, Fade({255, 60, 50, 255}, 0.55f));
    }

    // Your aiming line (yellow, faint) towards the crosshair
    if (g.screen == Screen::Playing) {
        Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), g.renderCam);
        DrawLineEx(p.gunTip(), mouseWorld, 1.5f, Fade({255, 215, 70, 255}, 0.3f));
    }

    drawBullets(g.bullets);   // bullets glow
    g.fx.draw();              // sparks, particles and damage numbers

    // Marker of your last known position
    bool investigating = false;
    for (const Enemy& e : g.enemies)
        if (e.alive && e.state == EnemyState::Investigate) investigating = true;
    if (investigating) {
        Vector2 m = g.alert.lastKnown;
        float pulse = 10 + 3 * std::sin((float)GetTime() * 8);
        DrawLineEx({m.x - pulse, m.y - pulse}, {m.x + pulse, m.y + pulse}, 3, {255, 70, 50, 220});
        DrawLineEx({m.x - pulse, m.y + pulse}, {m.x + pulse, m.y - pulse}, 3, {255, 70, 50, 220});
        DrawCircleLinesV(m, pulse + 6, {255, 70, 50, 160});
    }

    // "E" above the enemy you can take down
    if (g.screen == Screen::Playing && g.takedownTarget >= 0) {
        const Enemy& e = g.enemies[g.takedownTarget];
        int x = (int)(e.box.x + e.box.width / 2), y = (int)e.box.y - 36;
        DrawRectangleRounded({(float)x - 14, (float)y - 2, 28, 28}, 0.3f, 4, Fade(BLACK, 0.75f));
        DrawRectangleRoundedLinesEx({(float)x - 14, (float)y - 2, 28, 28}, 0.3f, 4, 2, {255, 215, 70, 255});
        DrawText("E", x - MeasureText("E", 22) / 2, y + 2, 22, {255, 215, 70, 255});
    }
}

int main(int argc, char** argv) {
    // Development options:
    //   --capture file.png     saves a screenshot after 90 frames and exits
    //   --level N              starts directly on level N (no title screen)
    //   --pos COL ROW          places the player on that map tile (with --level)
    std::string captureFile;
    int startIndex = -1, posCol = -1, posRow = -1;
    for (int i = 1; i + 1 < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--capture") captureFile = argv[i + 1];
        if (arg == "--level") startIndex = std::max(0, std::min(std::atoi(argv[i + 1]) - 1, (int)LEVELS.size() - 1));
        if (arg == "--pos" && i + 2 < argc) { posCol = std::atoi(argv[i + 1]); posRow = std::atoi(argv[i + 2]); }
    }
    int frameCount = 0;

    InitWindow(cfg::SCREEN_W, cfg::SCREEN_H, "Sombra y Llave");
    InitAudioDevice();
    initAudio();
    SetTargetFPS(60);

    Game game;
    game.camera.offset = {cfg::SCREEN_W / 2.0f, cfg::SCREEN_H / 2.0f};  // the target stays in the center
    game.camera.zoom   = 1.0f;
    game.lighting.init(cfg::SCREEN_W, cfg::SCREEN_H);
    startLevel(game, std::max(startIndex, 0));     // loads a level so there is a background behind the title
    if (startIndex < 0) game.screen = Screen::Title;
    if (posCol >= 0) {   // the feet end up at the bottom of the chosen tile
        game.player.reset({posCol * cfg::TILE + cfg::TILE / 2, (posRow + 1) * cfg::TILE});
        game.camera.target = game.player.center();
    }

    while (!WindowShouldClose()) {
        // Clamp dt so a hiccup (e.g. moving the window) does not go through walls
        float dt = std::fmin(GetFrameTime(), 1.0f / 30.0f);
        // When capturing, the mouse is fixed right of center so the crosshair shows in the image
        if (!captureFile.empty()) SetMousePosition(cfg::SCREEN_W * 3 / 4, cfg::SCREEN_H / 2);
        updateAudio();
        updateGame(game, dt);

        // During gameplay the system cursor is hidden: the crosshair is used instead
        if (game.screen == Screen::Playing && !IsCursorHidden()) HideCursor();
        if (game.screen != Screen::Playing && IsCursorHidden()) ShowCursor();

        // Drawing camera = normal camera + shake
        game.renderCam = game.camera;
        Vector2 shake = game.fx.shakeOffset();
        game.renderCam.offset.x += shake.x;
        game.renderCam.offset.y += shake.y;

        drawLights(game);   // prepared before BeginDrawing (it draws into its own texture)

        BeginDrawing();
        ClearBackground({14, 26, 28, 255});
        drawBackground(game.renderCam);   // parallax background (screen coordinates)
        BeginMode2D(game.renderCam);
            drawWorld(game);
        EndMode2D();
        game.lighting.draw();             // darkness layer on top of the world
        BeginMode2D(game.renderCam);
            drawOverDarkness(game);       // visors, bullets and effects visible in the dark
        EndMode2D();
        drawHUD(game);
        drawScreens(game);
        EndDrawing();

        if (!captureFile.empty() && ++frameCount == 90) { TakeScreenshot(captureFile.c_str()); break; }
    }

    game.lighting.unload();
    unloadAudio();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
