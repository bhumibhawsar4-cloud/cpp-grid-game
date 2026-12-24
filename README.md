# C++ Grid Game

A two-level terminal platform game built in C++ during my SkillMe DSA internship.

## Week 4 - Levels and Scoring

- Load two levels from text files
- Collect coins for 10 points each and earn 100 points per level
- Start, restart and finish the game through menu screens
- Check collisions, gravity, coins and level loading with `--test`

### Internship

This project was built during the remote [DSA internship](https://www.skill-me-intern.in/internships/cpp-dsa?utm_source=github&utm_medium=readme&utm_campaign=project_readme) at [SkillMe](https://www.skill-me-intern.in/?utm_source=github&utm_medium=readme). Each weekly milestone was reviewed and approved by the SkillMe team.

[![SkillMe DSA internship](https://img.shields.io/static/v1?label=SkillMe&message=DSA%20internship&color=4f46e5)](https://www.skill-me-intern.in/portfolio.html?student_id=2866)

Verified Proof of Work: https://www.skill-me-intern.in/portfolio.html?student_id=2866

## Controls

Press Enter to select a menu option. During play, press keys directly.

| Key | Action |
| --- | --- |
| A / D | Move left / right |
| W / Space | Jump |
| Q | Return to menu |

`@` is the player, `G` the goal, `C` a coin, `#` a solid platform and `^` a spike. Hitting a spike costs a life and returns you to the start of the level. You have three lives.

## Build, run and test

Use C++14 and an interactive terminal. Run these commands from the folder containing `main.cpp` and `levels/`.

```powershell
g++ -std=c++14 main.cpp -o grid-game.exe
.\grid-game.exe
.\grid-game.exe --test
```

On macOS or Linux, compile with `g++ -std=c++14 main.cpp -o grid-game` and run `./grid-game` or `./grid-game --test`.

## Level previews

These frames were rendered from the game output during automated playthroughs.

![Level 1](docs/level1.png)

![Level 2](docs/level2.png)

## Week 1 - Grid Movement

- 10x10 grid using 2D vectors
- Player movement with W, A, S, D
- Boundary checks, move counter and win condition

### Internship

This project was built during the remote [DSA internship](https://www.skill-me-intern.in/internships/cpp-dsa?utm_source=github&utm_medium=readme&utm_campaign=project_readme) at [SkillMe](https://www.skill-me-intern.in/?utm_source=github&utm_medium=readme). Each weekly milestone was reviewed and approved by the SkillMe team.

[![SkillMe DSA internship](https://img.shields.io/static/v1?label=SkillMe&message=DSA%20internship&color=4f46e5)](https://www.skill-me-intern.in/portfolio.html?student_id=2866)

Verified Proof of Work: https://www.skill-me-intern.in/portfolio.html?student_id=2866

## Week 2 - Obstacles and Lives

- Player class and obstacle struct
- Random obstacles and collision detection
- Three lives and game over condition

### Internship

This project was built during the remote [DSA internship](https://www.skill-me-intern.in/internships/cpp-dsa?utm_source=github&utm_medium=readme&utm_campaign=project_readme) at [SkillMe](https://www.skill-me-intern.in/?utm_source=github&utm_medium=readme). Each weekly milestone was reviewed and approved by the SkillMe team.

[![SkillMe DSA internship](https://img.shields.io/static/v1?label=SkillMe&message=DSA%20internship&color=4f46e5)](https://www.skill-me-intern.in/portfolio.html?student_id=2866)

Verified Proof of Work: https://www.skill-me-intern.in/portfolio.html?student_id=2866

## Week 3 - Physics and Gravity

Added basic physics to the C++ Grid Game.

### Features
- Gravity and vertical velocity
- Jumping with W or Space
- Solid platforms
- Real-time movement with A and D
- Spike collisions and 3 lives
- Reduced screen flickering

### What I Learned
Game loops, velocity, gravity and collision handling in C++.

### Internship
This project was built during the remote [DSA internship](https://www.skill-me-intern.in/internships/cpp-dsa?utm_source=github&utm_medium=readme&utm_campaign=project_readme) at [SkillMe](https://www.skill-me-intern.in/?utm_source=github&utm_medium=readme). Each weekly milestone was reviewed and approved by the SkillMe team.

[![SkillMe DSA internship](https://img.shields.io/static/v1?label=SkillMe&message=DSA%20internship&color=4f46e5)](https://www.skill-me-intern.in/portfolio.html?student_id=2866)

Verified Proof of Work: https://www.skill-me-intern.in/portfolio.html?student_id=2866
