# C++ Grid Game

Guide `@` to `G` across a 10×10 terminal grid. Week 3 adds gravity, jumping and solid platforms.

## Controls

Press Enter at the start prompt, then press keys directly during play.

| Key | Action |
| --- | --- |
| A / D | Move left / right |
| W / Space | Jump when supported from below |
| Q | Quit |

## Rules

`#` marks solid platforms and `^` marks spikes. Start with 3 lives. Attempting to enter a spike costs one life and blocks that movement. Spikes can support the player from above. Platforms and grid edges block movement without costing lives. Reach `G` to win. The counter records successful horizontal moves.

## Physics

The loop updates every 150 ms, about 6.7 ticks per second, so movement is visible in the terminal. Gravity adds 1 cell per tick to vertical velocity. Speed is capped at 3 cells per tick. Jumping sets velocity to -4 before gravity is applied, giving an initial upward step of 3 cells. The player can jump only when supported from below. Vertical movement checks each cell to prevent passing through platforms or spikes.

Each game places 5–8 spikes in distinct ground cells, excluding the start and goal. Two fixed platforms provide places to land.

## Build and run

From the repository root, use a C++17 compiler and an interactive terminal.

```sh
cd cpp-grid-game
g++ -std=c++17 main.cpp -o grid-game
```

Run `./grid-game` on macOS or Linux, or `./grid-game.exe` in Windows PowerShell.

For an optional CMake build, run from the `cpp-grid-game` folder

```sh
cmake -S . -B build
cmake --build build --config Release
```

The executable is in `build/` for single-config generators or `build/Release/` for multi-config generators.

## Project files

- `cpp-grid-game/main.cpp` contains the game loop, player, platforms, obstacles and input.
- `cpp-grid-game/CMakeLists.txt` provides the optional CMake build.
- `cpp-grid-game/.gitignore` excludes common build outputs.
