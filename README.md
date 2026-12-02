# Sombra y Llave

A 2D **platformer, stealth and shooter** game written in **C++17** with **[raylib](https://www.raylib.com/)**.
You make your way through a dark industrial base doing parkour, avoid the guards' flashlights
(or take them out), get the key one of them is carrying and bring it to the door. A boss waits
for you on level 5.

All the art is drawn with raylib's functions (rectangles, circles, triangles and lines) and the
sound effects are generated in code: the game uses no external images, and the only external
audio is the background music.

![Boss fight on level 5](docs/screenshots/boss.png)

## Download and play (no installation)

1. Go to **[Releases](https://github.com/Droom19/Sombra-y-llave-Project-cpp/releases/latest)** and
   download **`SombraYLlave-Windows.zip`**.
2. Unzip it and double-click **`SombraYLlave.exe`**.

That's it: no Visual Studio, compiler, Git or extra libraries needed. It is a single file with the
music inside. It runs on Windows 10/11 (64-bit) with graphics drivers that support OpenGL 3.3.

If Windows shows *"Windows protected your PC"*, click **More info → Run anyway** (it appears because
the game is not digitally signed).

| Title screen | Level 1 (tutorial) | Stealth: you've been spotted |
|---|---|---|
| ![Title](docs/screenshots/title.png) | ![Tutorial](docs/screenshots/tutorial.png) | ![Stealth](docs/screenshots/stealth.png) |

## Features

- **5 levels** plus title, "Taken down", "Level complete" and victory screens.
- **Parkour:** smooth acceleration, a 3.5-tile jump with a heavier fall, and **wall jumping**.
- **Stealth:** a dark stage; guards patrol with a flashlight whose cone is cut by walls (raycast).
  Crouched, they see you from less far away and your footsteps make no noise.
- **Shared alert:** if a guard sees you, all of them head to your last known position (marked with an X),
  search for a few seconds looking both ways, then go back to patrolling.
- **Combat:** shoot with the mouse; take enemies down silently with **E** if they can't see you.
- **Enemies:**
  - **Guard:** pistol, dies from 1 shot.
  - **Heavy:** shotgun firing 3 pellets (up, center and down), dies from 3 shots.
  - **Boss (Commander Krag):** 1.5 times bigger, dies from 5 shots, deals 5 damage, can't be taken
    down, and never forgets you once it spots you.
- **Effects:** muzzle flash, sparks, particles, floating damage numbers and camera shake.
- **Sound:** 11 sound effects generated in code and a synthwave background track (see Credits).

## Controls

| Action | Key |
|---|---|
| Move | **A / D** |
| Jump / wall jump | **W** or **Space** |
| Crouch (harder to see, no footstep noise) | **S** |
| Aim | **Mouse** |
| Shoot | **Left click** |
| Melee takedown (close and unseen) | **E** |
| Restart level | **R** |
| Start / continue | **Enter** |

## How to play

1. Find the guard carrying the key: it drops it when eliminated. On level 5 the boss carries it.
2. Pick it up and touch the door. The door is **red** without the key and **green** with it.
3. The **STATUS** indicator (bottom left) tells you whether you are **HIDDEN**, being **SEARCHED** for
   or **DETECTED**. The cone color means the same thing: yellow, orange or red.
4. You have **15 health**, refilled at the start of each level. Enemies deal 2 per hit on levels 1–2
   and 3 on levels 3–5. Shooting makes noise; taking down with E is silent.

**Tip:** sneak up **crouched** from behind to take enemies down without being heard. Boxes give
cover: crouched behind one, the flashlight can't reach you.

## How to build

*Only needed if you want to compile the game yourself; to just play it, see "Download and play".*

You don't need to install raylib: **CMake downloads it by itself** as a .zip the first time
(with `FetchContent`, no Git required). You need an internet connection for that first build.

### Requirements

- Windows with **Visual Studio 2022 or later** and the
  **"Desktop development with C++"** workload (it includes the compiler and CMake).

The Release build links the C++ runtime statically and embeds the music, so the resulting
`SombraYLlave.exe` can be copied to any Windows PC and run on its own.

### Option A — Visual Studio

1. *File → Open → Folder…* and choose the project folder. Visual Studio detects the
   `CMakeLists.txt` and configures the project (the first time takes a while because it downloads raylib).
2. At the top, in the startup item selector, choose **SombraYLlave.exe**.
3. Press **▶**.

### Option B — Terminal

Open **"Developer PowerShell for VS"** (from the Start menu, so that `cmake` is available) in the
project folder and run:

```
cmake -B build
cmake --build build --config Release
```

The game ends up in `build\Release\SombraYLlave.exe`.

### Development options

The executable accepts a few options, useful for testing or taking screenshots:

| Option | What it does |
|---|---|
| `--level N` | Starts directly on level N (1–5), skipping the title screen |
| `--pos COL ROW` | Places the player on that map tile (together with `--level`) |
| `--capture file.png` | Saves a screenshot after 90 frames (1.5 s) and closes the game |

Example (this is how the boss screenshot was taken):

```
build\Release\SombraYLlave.exe --level 5 --pos 45 17 --capture boss.png
```

## Tweaking and modding

- **`src/config.h`** gathers every number in the game: speeds, jump, health, damage per level,
  fire rate, flashlight range and aperture, guard hearing, boss and Heavy stats, darkness level, etc.
- **`src/levels.h`** holds the 5 levels as arrays of strings, one character per 48 px tile:

| Character | Meaning |
|---|---|
| `.` | empty |
| `#` | metal tile |
| `B` | box (cover) |
| `=` | platform (can be passed through from below) |
| `P` | player start |
| `E` | guard |
| `H` | Heavy |
| `X` | boss |
| `D` | door (marks the bottom tile; it is 2 tiles tall) |
| `L` | emergency lamp |

When designing: a jump rises at most 3.5 tiles (keep steps at 3 tiles or less) and shafts for
wall jumping should be 2–3 tiles wide.

### Background music

`assets/music.mp3` is **embedded inside the .exe** when building (see `src/resources.rc`).
If a file `assets/music.mp3` (or `.ogg`) is placed next to the executable, that one is played
instead, so the song can be swapped without recompiling. If neither exists, the game falls back to
an ambient track generated in code.

## Code structure

```
CMakeLists.txt        build configuration; downloads raylib with FetchContent
src/main.cpp          main loop, game logic and drawing order
src/game.h            state of a play session (player, enemies, bullets, key...)
src/config.h          tunable constants
src/player.h/.cpp     movement, jumping, wall jumping, crouching, damage
src/enemy.h/.cpp      guards, Heavy and boss: states, vision, hearing and attacks
src/level.h/.cpp      level loading, grid collisions and raycasting (DDA)
src/levels.h          the 5 levels
src/combat.h/.cpp     bullets
src/lighting.h/.cpp   darkness in a RenderTexture, cut out by the lights
src/art.h/.cpp        all the art (soldiers, stage, parallax background)
src/effects.h/.cpp    sparks, particles, damage numbers, camera shake
src/hud.h/.cpp        HUD and screens
src/audio.h/.cpp      sound effects generated in code and music loading
src/embedded.h/.cpp   reads the music embedded inside the .exe (Windows resource API)
src/resources.rc      list of files embedded inside the .exe
assets/               background music (embedded in the .exe and copied next to it)
docs/screenshots/     screenshots for this README
```

## Credits

- **[raylib](https://github.com/raysan5/raylib)** — a game programming library created by
  Ramon Santamaria ([@raysan5](https://github.com/raysan5)) and contributors, under the zlib/libpng license.
- **Background music:** "Slow Sci-Fi Synthwave Underscore" by **Cyberwave Orchestra**
  ([Pixabay](https://pixabay.com/), Pixabay Content License). Included only for this course
  assignment; it is not distributed separately.
- Original art and sound effects, generated in code for this project.
