#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <conio.h>
#include <windows.h>
#else
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

using namespace std;

const int GRID_SIZE = 10;
const int GRAVITY = 1;
const int JUMP_SPEED = -4;
const int MAX_SPEED = 3;
const int TICK_MS = 150;
const int GOAL_X = GRID_SIZE - 1;
const int GOAL_Y = GRID_SIZE - 1;

int limitValue(int value, int low, int high) {
    return max(low, min(value, high));
}

void waitForTick(chrono::steady_clock::time_point deadline) {
    auto delay = chrono::duration_cast<chrono::milliseconds>(
        deadline - chrono::steady_clock::now()).count();
    if (delay <= 0) return;
#ifdef _WIN32
    Sleep(static_cast<DWORD>(delay));
#else
    usleep(static_cast<useconds_t>(delay * 1000));
#endif
}

struct Obstacle {
    int x;
    int y;
    char symbol = '^';
};

struct Platform {
    int x;
    int y;
    int width;

    bool contains(int px, int py) const {
        return py == y && px >= x && px < x + width;
    }
};

bool onPlatform(int x, int y, const vector<Platform>& platforms) {
    for (const auto& platform : platforms) {
        if (platform.contains(x, y)) return true;
    }
    return false;
}

bool onObstacle(int x, int y, const vector<Obstacle>& obstacles) {
    for (const auto& obstacle : obstacles) {
        if (obstacle.x == x && obstacle.y == y) return true;
    }
    return false;
}

class Player {
    int x = 0;
    int y = GRID_SIZE - 1;
    int vy = 0;

public:
    int getX() const { return x; }
    int getY() const { return y; }

    bool grounded(const vector<Platform>& platforms, const vector<Obstacle>& obstacles) const {
        return y == GRID_SIZE - 1 || onPlatform(x, y + 1, platforms) ||
               onObstacle(x, y + 1, obstacles);
    }

    // Return true when a move touches a hazard. Platforms simply block movement.
    bool update(int dx, bool jump, const vector<Platform>& platforms,
                const vector<Obstacle>& obstacles) {
        bool onGround = grounded(platforms, obstacles);
        if (jump && onGround && vy >= 0) vy = JUMP_SPEED;

        vy = limitValue(vy + GRAVITY, -MAX_SPEED, MAX_SPEED);
        if (onGround && vy > 0) vy = 0;

        // Move one cell at a time so a fast fall cannot pass through a platform.
        int step = (vy > 0) ? 1 : -1;
        int distance = abs(vy);
        for (int i = 0; i < distance; ++i) {
            int nextY = y + step;
            if (nextY < 0 || nextY >= GRID_SIZE || onPlatform(x, nextY, platforms)) {
                vy = 0;
                break;
            }
            if (onObstacle(x, nextY, obstacles)) {
                vy = 0;
                return true;
            }
            y = nextY;
        }

        int nextX = limitValue(x + dx, 0, GRID_SIZE - 1);
        if (onPlatform(nextX, y, platforms)) return false;
        if (onObstacle(nextX, y, obstacles)) return true;
        x = nextX;
        return false;
    }
};

vector<Obstacle> generateObstacles() {
    // The start and goal stay clear. Hazards sit on the ground.
    vector<int> columns;
    for (int x = 1; x < GRID_SIZE - 1; ++x) columns.push_back(x);
    mt19937 engine(random_device{}());
    shuffle(columns.begin(), columns.end(), engine);
    int count = uniform_int_distribution<int>(5, 8)(engine);
    vector<Obstacle> obstacles;
    for (int i = 0; i < count; ++i) obstacles.push_back({columns[i], GRID_SIZE - 1, '^'});
    return obstacles;
}

void draw(ostream& out, const Player& player, const vector<Platform>& platforms,
          const vector<Obstacle>& obstacles) {
    vector<vector<char>> grid(GRID_SIZE, vector<char>(GRID_SIZE, '.'));
    grid[GOAL_Y][GOAL_X] = 'G';
    for (const auto& platform : platforms) {
        for (int x = platform.x; x < platform.x + platform.width; ++x) {
            grid[platform.y][x] = '#';
        }
    }
    for (const auto& obstacle : obstacles) grid[obstacle.y][obstacle.x] = obstacle.symbol;
    grid[player.getY()][player.getX()] = '@';
    for (const auto& row : grid) {
        for (char cell : row) out << cell << ' ';
        out << '\n';
    }
    out << string(GRID_SIZE * 2 - 1, '-') << '\n';
}

string screenLine(string text) {
    if (text.size() < 45) text += string(45 - text.size(), ' ');
    return text + '\n';
}

// Read keys without stopping the game loop.
class Keyboard {
#ifndef _WIN32
    termios original{};
    bool configured = false;
#endif
public:
    Keyboard() {
#ifndef _WIN32
        if (tcgetattr(STDIN_FILENO, &original) == 0) {
            termios settings = original;
            settings.c_lflag &= ~(ICANON | ECHO);
            settings.c_cc[VMIN] = 1;
            settings.c_cc[VTIME] = 0;
            configured = tcsetattr(STDIN_FILENO, TCSANOW, &settings) == 0;
        }
#endif
    }
    ~Keyboard() {
#ifndef _WIN32
        if (configured) tcsetattr(STDIN_FILENO, TCSANOW, &original);
#endif
    }
    // -1 means no key is waiting, -2 means input has closed.
    int readKey() {
#ifdef _WIN32
        if (!_kbhit()) return -1;
        int key = _getch();
        if (key == 0 || key == 224) {
            _getch();
            return -1;
        }
        return key;
#else
        fd_set input;
        FD_ZERO(&input);
        FD_SET(STDIN_FILENO, &input);
        timeval timeout{0, 0};
        int ready = select(STDIN_FILENO + 1, &input, nullptr, nullptr, &timeout);
        if (ready < 0) return -2;
        if (ready == 0) return -1;
        unsigned char key;
        if (read(STDIN_FILENO, &key, 1) != 1) return -2;
        return key;
#endif
    }
};

class Screen {
#ifdef _WIN32
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD originalMode = 0;
    bool ansi = false;
#endif
    bool firstFrame = true;
public:
    Screen() {
#ifdef _WIN32
        // Older MinGW headers may not name this Windows console flag.
        const DWORD virtualTerminalProcessing = 0x0004;
        if (GetConsoleMode(output, &originalMode)) {
            ansi = SetConsoleMode(output, originalMode | virtualTerminalProcessing) != 0;
        }
#endif
    }
    ~Screen() {
#ifdef _WIN32
        if (ansi) SetConsoleMode(output, originalMode);
#endif
    }
    void present(const string& frame) {
#ifdef _WIN32
        if (!ansi) {
            COORD home = {0, 0};
            if (firstFrame) system("cls");
            SetConsoleCursorPosition(output, home);
            cout << frame << flush;
            firstFrame = false;
            return;
        }
#endif
        // Clear once, then move the cursor home for each completed frame.
        string update = firstFrame ? "\033[2J\033[H" : "\033[H";
        update += frame;
        cout << update << flush;
        firstFrame = false;
    }
};

int main() {
    Player player;
    vector<Platform> platforms{{2, 7, 3}, {6, 5, 3}};
    vector<Obstacle> obstacles = generateObstacles();
    int lives = 3;
    int moves = 0;
    bool won = false;
    bool quit = false;

    cout << "Reach G. Avoid ^ spikes and land on # platforms.\n"
         << "A/D = left/right, W or Space = jump, Q = quit.\n"
         << "You have 3 lives. Press Enter to start..." << flush;
    cin.get();

    {
        Keyboard keyboard;
        Screen screen;
        auto nextTick = chrono::steady_clock::now();
        while (!won && !quit && lives > 0) {
            int dx = 0;
            bool jump = false;
            int key;
            while ((key = keyboard.readKey()) != -1) {
                if (key == -2 || key == 'q' || key == 'Q') {
                    quit = true;
                    break;
                }
                if (key == 'a' || key == 'A') dx = -1;
                if (key == 'd' || key == 'D') dx = 1;
                if (key == 'w' || key == 'W' || key == ' ') jump = true;
            }
            if (quit) break;

            int oldX = player.getX();
            if (player.update(dx, jump, platforms, obstacles)) --lives;
            if (player.getX() != oldX) ++moves;
            won = player.getX() == GOAL_X && player.getY() == GOAL_Y;

            ostringstream frame;
            draw(frame, player, platforms, obstacles);
            ostringstream status;
            status << "Lives: " << lives << "  Horizontal moves: " << moves;
            frame << screenLine(status.str())
                  << screenLine("A/D: move   W/Space: jump   Q: quit");
            screen.present(frame.str());
            nextTick += chrono::milliseconds(TICK_MS);
            if (nextTick < chrono::steady_clock::now()) nextTick = chrono::steady_clock::now();
            waitForTick(nextTick);
        }
        ostringstream finalFrame;
        draw(finalFrame, player, platforms, obstacles);
        ostringstream status;
        status << "Lives: " << lives << "  Horizontal moves: " << moves;
        finalFrame << screenLine(status.str());
        if (won) finalFrame << screenLine("You reached the goal. You win!");
        else if (lives == 0) finalFrame << screenLine("Game over. You lost all your lives.");
        else finalFrame << screenLine("Game ended.");
        screen.present(finalFrame.str());
    }
    return 0;
}
