# C++ Grid Game

A turn-based terminal game built with C++. Guide `@` across a 10×10 grid to reach `G` while avoiding `#` obstacles.

## Controls

Press a key and then Enter for each move.

| Key | Action |
| --- | --- |
| W | Up |
| A | Left |
| S | Down |
| D | Right |
| Q | Quit |

## Rules

- Start with 3 lives. Hitting an obstacle costs one life and leaves you in place.
- Grid edges block movement without costing a life.
- Only successful moves increase the move counter.
- Each game generates 5–8 obstacles in distinct cells and checks that the goal is reachable.
- Reach the goal to win. Losing all lives ends the game.

## Build and run

From the repository root, use a C++17 compiler such as g++.

```sh
cd cpp-grid-game
g++ -std=c++17 main.cpp -o grid-game
```

Run `./grid-game` on macOS or Linux, or `./grid-game.exe` in Windows PowerShell.

## Code

`Player` handles movement and collisions. `Obstacle` stores each obstacle's position and symbol. The grid uses `grid[y][x]`, where `y` is the row and `x` is the column.
