# GRAVITY GUY

### Flip gravity. Dodge the Rift. Keep running.

**Gravity Guy: Rift Runner** is a fast-paced, side-scrolling arcade game made as a
first-year Computer Science class project for **Sir Jaudat** in **FOCP
(Fundamentals of Computer Programming)**.

Run across an endless stretch of space, switch between the floor and ceiling to
avoid hazards, and see how far you can make it. Play solo, race an AI rival,
team up locally, or take on the Sir Jaudat trial.

> **Project:** FOCP — Fundamentals of Computer Programming  
> **Level:** 1st-year Computer Science  
> **Language:** C++  
> **Graphics and audio:** Raylib

---

## At a glance

| | |
|---|---|
| **Genre** | Arcade runner / gravity-flipping platformer |
| **Players** | 1–4 locally |
| **Game modes** | Rival Run, Solo Run, Local Co-op, Sir Jaudat trial |
| **Difficulty** | Easy, Medium, Hard |
| **Window** | Resizable; designed around a 1280 × 720 game canvas |
| **Progress** | XP, skins, stats, and leaderboards saved locally |

## The objective

Keep moving and survive as long as possible. Your runner automatically dashes
forward; you control **when to flip gravity**. Land on the ceiling to get past a
floor barrier, then flip back when the next obstacle or gap calls for it. Avoid
stone barriers, moving drones, gaps, and—depending on the mode—a rival or the Rift
Warden.

Distance is your score. Runs also earn XP, which you can spend on new runner
skins. In the **Sir Jaudat** mode, survive the encounter for **120 seconds** to
restore the Rift.

## Game modes

- **Rival Run** — Race an AI runner. Stay ahead and avoid colliding with them.
- **Solo Run** — Take on the course without a rival.
- **Local Co-op** — Play together on one keyboard with 2–4 players. The round
  ends when a player is eliminated.
- **Sir Jaudat** — Face the Rift Warden's projectile attacks and survive for
  two minutes. This mode is a survival challenge rather than a leaderboard
  run.

Each run can be played on **Easy**, **Medium**, or **Hard**. Higher difficulties
introduce more hazards and trickier gaps.

## Controls

### During a run

| Player / action | Key |
|---|---|
| Player 1 — flip gravity | `Space` or **left mouse button** |
| Player 2 — flip gravity (Co-op) | `W` or `Left Ctrl` |
| Player 3 — flip gravity (Co-op) | `I` |
| Player 4 — flip gravity (Co-op) | `Numpad 8` |
| Pause | `Esc` |
| Toggle sound | `M` |
| Toggle fullscreen | `F11` |

Gravity can be flipped when your runner is standing on a surface. A flip sends
the runner toward the opposite surface.

### Menus and keyboard shortcuts

| Key | Action |
|---|---|
| `Left` / `Right` | Choose a game mode; change settings or menu selections |
| `Up` / `Down` | Choose difficulty; move through settings |
| `Enter` | Start, confirm, or resume |
| `F1` | Settings |
| `F2` | Difficulty leaderboards |
| `F3` | Skin Studio |
| `F4` | Runner profile and stats |
| `F5` | Story |
| `F6` | Toggle the instructions popup |
| `+` / `-` | Add or remove Co-op players on the title screen |
| `R` | Restart the current round while paused |
| `Q` | Return to the title screen while paused |

Menus can also be navigated with the mouse. Use the corner **Instructions**
button (or `F6`) to view the keyboard guide and rules without leaving the
current screen. Type your runner name on the title screen; you can edit it
again after a run.

## Progression

- **Earn XP** by covering distance. Longer runs earn more.
- **Build a streak** by finishing a run beyond 600 metres; streaks add an XP
  bonus to later run results.
- **Unlock and equip skins** in the Skin Studio. The Solar skin is free; the
  other skins cost XP.
- **Check your records** in the profile and in separate Easy, Medium, and Hard
  leaderboards.

Your progress is stored in `gravity_guy_save.dat` in the game's working
directory. It contains your XP, skin ownership and selection, streak/run stats,
and leaderboard entries. Keep this file if you want to keep your progress.

The game does not use accounts or online authentication; this save file stays on your device.

Run speed increases gradually with distance, up to 2×. Adjust **Manual Speed** in Settings at any time to change the starting speed; the combined speed is capped at 3×.

## Getting started

### Run a provided Windows build

This repository includes `game.exe` and `game_polished.exe`. On Windows, try
opening either executable. If it does not start on your system, build from
source using the instructions below.

### Build from source on Windows

You will need:

- A C++ compiler with **C++17** support (for example, MinGW-w64 / MSYS2 MinGW).
- **Raylib** installed and available to that compiler.

From the project directory, compile and link with Raylib and its Windows system
libraries:

```powershell
g++ main.cpp -std=c++17 -O2 -Wall -Wextra -o gravity-guy.exe `
  -lraylib -lopengl32 -lgdi32 -lwinmm
```

The exact include and library search paths depend on how Raylib and your
compiler were installed. Add the appropriate `-I` and `-L` options if your
installation is not already on the compiler's search paths. Then run:

```powershell
.\gravity-guy.exe
```

Raylib setup and platform-specific build guidance:
[raylib.com](https://www.raylib.com/)

## Project structure

```text
gravity-guy/
├── main.cpp               # Game logic, rendering, menus, and audio
├── game.exe               # Included Windows executable
├── game_polished.exe      # Included Windows executable
├── gravity_guy_save.dat   # Local save data
├── assets/
│   └── blood/             # CC0 splat sprites used by the death effect
└── README.md
```

Most visuals and all sound effects and music are generated in code. The death
effect uses Kenney's CC0 Splat Pack sprites; their source and license are
included in `assets/blood/LICENSE.txt` ([asset page](https://kenney.nl/assets/splat-pack)).
On Windows the game tries Segoe UI and Arial for the interface font, then falls
back to Raylib's default font.

## Behind the game

The project brings together core programming concepts in a playable form:

- **Game loop and state:** menu screens, gameplay, pause, and game-over flow.
- **Input and control:** keyboard and mouse input, including local multiplayer.
- **Movement and physics:** velocity, gravity, surface collisions, and flipping.
- **Collision detection:** runners, platforms, moving hazards, and projectiles.
- **Procedural gameplay:** the course and its hazards are generated as you run.
- **Data structures:** vectors hold active players, level pieces, effects, and
  score entries.
- **Functions and reusable logic:** simulation, rendering, input, and saving are
  organized into focused routines.
- **Persistent data:** a local file keeps progression and leaderboard records
  between sessions.

## Easter eggs

Type these words during a run to trigger hidden effects:

| Word | Effect |
|---|---|
| `RIFT` | Toggle the Rift Shield |
| `BOOST` | Toggle a speed boost |
| `PARTY` | Toggle Party Mode |
| `JAUDAT` | Trigger an 8-second Rift Surge in the boss encounter |

These are optional secrets—not required to play or complete the challenge.

---

**Made for FOCP with appreciation for Sir Jaudat.**