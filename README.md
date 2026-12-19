# C++ Grid Game

A turn-based terminal game on a 10×10 grid. Guide `@` to `G` while avoiding `#` obstacles.

## Controls

Press a key and then Enter.

| Key | Action |
| --- | --- |
| W | Up |
| S | Down |
| A | Left |
| D | Right |
| Q | Quit |

## Rules

- Start with 3 lives. Trying to enter an obstacle costs one life and leaves you in place.
- Moving outside the grid is blocked without costing a life.
- Only successful moves count toward the move counter.
- Reach `G` to win. Losing all lives ends the game.
- Each game places 5–8 obstacles in distinct cells, excluding the start and goal. The game checks that a route to the goal exists.

## Build and run

With a C++17 compiler such as g++:

```sh
g++ -std=c++17 main.cpp -o grid-game
```

Run `./grid-game` on macOS or Linux, or `./grid-game.exe` in Windows PowerShell.

## Code

`Player` stores the position and checks movement. `Obstacle` stores a position and symbol. `draw` builds and prints the grid. Coordinates use `grid[y][x]`, where `y` is the row and `x` is the column.

