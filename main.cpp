#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <conio.h>
#include <windows.h>
#else
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

using namespace std;

const int GRAVITY = 1;
const int JUMP_SPEED = -4;
const int MAX_SPEED = 3;
const int TICK_MS = 150;
const int COIN_POINTS = 10;
const int LEVEL_POINTS = 100;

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

struct Level {
    vector<string> rows;
    int width = 0;
    int height = 0;
    int startX = 0;
    int startY = 0;
    int goalX = 0;
    int goalY = 0;

    char tile(int x, int y) const {
        if (x < 0 || x >= width || y < 0 || y >= height) return '#';
        return rows[y][x];
    }

    int collectCoin(int x, int y) {
        if (tile(x, y) != 'C') return 0;
        rows[y][x] = '.';
        return COIN_POINTS;
    }
};

bool readLevel(istream& input, Level& level, string& error) {
    Level parsed;
    string line;
    int starts = 0;
    int goals = 0;
    while (getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.size() > 32 || parsed.rows.size() >= 16) {
            error = "Level rows must be nonempty and at most 32x16.";
            return false;
        }
        if (parsed.rows.empty()) parsed.width = static_cast<int>(line.size());
        if (static_cast<int>(line.size()) != parsed.width) {
            error = "All level rows must have the same width.";
            return false;
        }
        int y = static_cast<int>(parsed.rows.size());
        for (int x = 0; x < parsed.width; ++x) {
            char cell = line[x];
            if (cell == '@') {
                ++starts;
                parsed.startX = x;
                parsed.startY = y;
                line[x] = '.';
            } else if (cell == 'G') {
                ++goals;
                parsed.goalX = x;
                parsed.goalY = y;
            } else if (cell != '.' && cell != '#' && cell != 'C' && cell != '^') {
                error = "Unknown level character.";
                return false;
            }
        }
        parsed.rows.push_back(line);
    }
    parsed.height = static_cast<int>(parsed.rows.size());
    if (parsed.width < 3 || parsed.height < 3 || starts != 1 || goals != 1) {
        error = "Level needs at least 3x3 cells, one @ and one G.";
        return false;
    }
    level = parsed;
    return true;
}

bool loadLevel(const string& path, Level& level, string& error) {
    ifstream file(path.c_str());
    if (!file) {
        error = "Cannot open " + path;
        return false;
    }
    return readLevel(file, level, error);
}

enum class MoveResult { Moved, Blocked, Hit, Goal };

class Player {
    int x = 0;
    int y = 0;
    int vy = 0;

    MoveResult enter(int nx, int ny, Level& level, int& score) {
        char cell = level.tile(nx, ny);
        if (cell == '#') return MoveResult::Blocked;
        if (cell == '^') return MoveResult::Hit;
        x = nx;
        y = ny;
        score += level.collectCoin(x, y);
        if (x == level.goalX && y == level.goalY) return MoveResult::Goal;
        return MoveResult::Moved;
    }

public:
    void reset(const Level& level) {
        x = level.startX;
        y = level.startY;
        vy = 0;
    }

    int getX() const { return x; }
    int getY() const { return y; }
    int getVelocity() const { return vy; }

    bool grounded(const Level& level) const {
        return level.tile(x, y + 1) == '#';
    }

    MoveResult update(int dx, bool jump, Level& level, int& score) {
        bool onGround = grounded(level);
        if (jump && onGround && vy >= 0) vy = JUMP_SPEED;
        vy = limitValue(vy + GRAVITY, -MAX_SPEED, MAX_SPEED);
        if (onGround && vy > 0) vy = 0;

        int step = vy > 0 ? 1 : -1;
        int distance = abs(vy);
        for (int i = 0; i < distance; ++i) {
            MoveResult result = enter(x, y + step, level, score);
            if (result == MoveResult::Blocked) {
                vy = 0;
                break;
            }
            if (result != MoveResult::Moved) return result;
        }
        if (dx != 0) return enter(x + dx, y, level, score);
        return MoveResult::Moved;
    }
};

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
    bool firstFrame = true;
    size_t previousLines = 0;
    string lastFrame;
#ifdef _WIN32
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD originalMode = 0;
    bool console = false;
    bool ansi = false;
    bool modeChanged = false;
    size_t previousWidth = 0;
    size_t previousHeight = 0;
#endif
public:
    Screen() {
#ifdef _WIN32
        const DWORD virtualTerminalProcessing = 0x0004;
        if (GetConsoleMode(output, &originalMode)) {
            console = true;
            modeChanged = SetConsoleMode(output, originalMode | 0x0001 | virtualTerminalProcessing) != 0;
            ansi = modeChanged;
        }
        // VS Code can expose the terminal as a pipe instead of a console handle.
        const char* terminal = getenv("TERM_PROGRAM");
        if (!ansi && ((terminal && string(terminal) == "vscode") ||
                      getenv("VSCODE_PID") || getenv("WT_SESSION"))) ansi = true;
#endif
    }

    ~Screen() {
#ifdef _WIN32
        if (modeChanged) SetConsoleMode(output, originalMode);
#endif
    }

    // Menu input is echoed by the terminal, so start a fresh frame afterward.
    void resetAnchor() {
        firstFrame = true;
        previousLines = 0;
        lastFrame.clear();
    }

    void present(const string& frame) {
        if (frame == lastFrame) return;
        istringstream input(frame);
        vector<string> lines;
        string line;
        while (getline(input, line)) lines.push_back(line);
#ifdef _WIN32
        if (!console && !ansi) {
            cout << frame << flush;
            lastFrame = frame;
            return;
        }
        if (!ansi) {
            if (firstFrame) system("cls");
            COORD home = {0, 0};
            SetConsoleCursorPosition(output, home);
            for (const auto& text : lines) previousWidth = max(previousWidth, text.size());
            previousHeight = max(previousHeight, lines.size());
            ostringstream update;
            for (size_t i = 0; i < previousHeight; ++i) {
                string text = i < lines.size() ? lines[i] : "";
                update << text << string(previousWidth - text.size(), ' ') << '\n';
            }
            cout << update.str() << flush;
            firstFrame = false;
            lastFrame = frame;
            return;
        }
#endif
        string update;
        if (firstFrame) update = "\033[2J\033[H";
        else if (previousLines > 0) {
            ostringstream move;
            move << "\033[" << previousLines << "A\r";
            update = move.str();
        }
        size_t rows = max(previousLines, lines.size());
        for (size_t i = 0; i < rows; ++i) {
            update += "\033[2K\r";
            if (i < lines.size()) update += lines[i];
            update += '\n';
        }
        if (rows > lines.size()) {
            ostringstream move;
            move << "\033[" << rows - lines.size() << "A\r";
            update += move.str();
        }
        cout << update << flush;
        previousLines = lines.size();
        firstFrame = false;
        lastFrame = frame;
    }
};

string renderLevel(const Level& level, const Player& player, int number,
                   int score, int lives) {
    ostringstream out;
    out << "Level " << number << "   Score " << score << "   Lives " << lives << '\n';
    for (int y = 0; y < level.height; ++y) {
        for (int x = 0; x < level.width; ++x) {
            char cell = (x == player.getX() && y == player.getY()) ? '@' : level.tile(x, y);
            out << cell << ' ';
        }
        out << '\n';
    }
    out << "A/D: move   W/Space: jump   Q: quit\n";
    return out.str();
}

enum class PlayResult { Goal, Lost, Quit };
enum class GameState { Menu, Playing, GameOver, YouWin, Quit };

PlayResult playLevel(Level& level, int number, int& score, int& lives, Screen& screen) {
    Player player;
    player.reset(level);
    Keyboard keyboard;
    auto nextTick = chrono::steady_clock::now();
    screen.present(renderLevel(level, player, number, score, lives));
    while (lives > 0) {
        int dx = 0;
        bool jump = false;
        int key;
        while ((key = keyboard.readKey()) != -1) {
            if (key == -2 || key == 'q' || key == 'Q') return PlayResult::Quit;
            if (key == 'a' || key == 'A') dx = -1;
            if (key == 'd' || key == 'D') dx = 1;
            if (key == 'w' || key == 'W' || key == ' ') jump = true;
        }
        MoveResult result = player.update(dx, jump, level, score);
        if (result == MoveResult::Hit) {
            --lives;
            if (lives > 0) player.reset(level);
        }
        screen.present(renderLevel(level, player, number, score, lives));
        if (result == MoveResult::Goal) return PlayResult::Goal;
        if (lives == 0) return PlayResult::Lost;
        nextTick += chrono::milliseconds(TICK_MS);
        if (nextTick < chrono::steady_clock::now()) nextTick = chrono::steady_clock::now();
        waitForTick(nextTick);
    }
    return PlayResult::Lost;
}

string parentPath(const string& path) {
    size_t pos = path.find_last_of("/\\");
    return pos == string::npos ? "." : path.substr(0, pos);
}

string findLevelDirectory(const string& executable) {
    string base = parentPath(executable);
    vector<string> candidates = {"levels", "../levels", "../../levels",
                                 base + "/levels", base + "/../levels",
                                 base + "/../../levels"};
    for (const auto& dir : candidates) {
        ifstream file((dir + "/level1.txt").c_str());
        if (file) return dir;
    }
    return "";
}

bool testLevelFiles(const string& dir) {
    Level first, second;
    string error;
    return loadLevel(dir + "/level1.txt", first, error) &&
           loadLevel(dir + "/level2.txt", second, error);
}

bool testCollision() {
    istringstream input(".....\n.....\n@#^G.\n");
    Level level;
    string error;
    if (!readLevel(input, level, error)) return false;
    Player player;
    player.reset(level);
    int score = 0;
    if (player.update(1, false, level, score) != MoveResult::Blocked || player.getX() != 0)
        return false;
    istringstream hazardInput(".....\n.....\n@^G..\n");
    if (!readLevel(hazardInput, level, error)) return false;
    player.reset(level);
    return player.update(1, false, level, score) == MoveResult::Hit && player.getX() == 0;
}

bool testCoins() {
    istringstream input(".....\n.....\n@C.G.\n");
    Level level;
    string error;
    if (!readLevel(input, level, error)) return false;
    Player player;
    player.reset(level);
    int score = 0;
    player.update(1, false, level, score);
    player.update(-1, false, level, score);
    player.update(1, false, level, score);
    return score == COIN_POINTS && level.tile(1, 2) == '.';
}

bool testGravity() {
    istringstream input(".....\n.....\n.....\n.....\n.....\n.....\n.....\n@..G.\n");
    Level level;
    string error;
    if (!readLevel(input, level, error)) return false;
    Player jumping, falling;
    jumping.reset(level);
    int score = 0;
    jumping.update(0, true, level, score);
    falling = jumping;
    jumping.update(0, true, level, score);
    falling.update(0, false, level, score);
    return limitValue(9, -MAX_SPEED, MAX_SPEED) == MAX_SPEED &&
           limitValue(-9, -MAX_SPEED, MAX_SPEED) == -MAX_SPEED &&
           jumping.getY() == 2 && jumping.getY() == falling.getY();
}

int runTests(const string& dir) {
    struct Test { const char* name; bool passed; };
    vector<Test> tests = {
        {"Level files", testLevelFiles(dir)},
        {"Solid collision", testCollision()},
        {"Coin scoring", testCoins()},
        {"Gravity and air jump", testGravity()}
    };
    int failures = 0;
    for (const auto& test : tests) {
        cout << (test.passed ? "PASS " : "FAIL ") << test.name << '\n';
        if (!test.passed) ++failures;
    }
    return failures == 0 ? 0 : 1;
}

char readChoice(const string& choices) {
    string line;
    while (getline(cin, line)) {
        if (!line.empty()) {
            char choice = static_cast<char>(tolower(static_cast<unsigned char>(line[0])));
            if (choices.find(choice) != string::npos) return choice;
        }
        cout << "Choose one of " << choices << " and press Enter: " << flush;
    }
    return 'q';
}

int main(int argc, char* argv[]) {
    string dir = findLevelDirectory(argc > 0 ? argv[0] : ".");
    if (dir.empty()) {
        cerr << "Cannot find levels/level1.txt. Run from the project folder.\n";
        return 1;
    }
    if (argc > 1 && string(argv[1]) == "--test") return runTests(dir);
    if (argc > 1) {
        cerr << "Usage: grid-game [--test]\n";
        return 1;
    }

    Screen screen;
    GameState state = GameState::Menu;
    int levelNumber = 1;
    int score = 0;
    int lives = 3;
    while (state != GameState::Quit) {
        switch (state) {
        case GameState::Menu: {
            screen.present("C++ GRID GAME\n\nReach G, collect C, avoid ^.\n"
                           "A/D: move   W/Space: jump   Q: quit\n\nP: Play   Q: Quit\n");
            char choice = readChoice("pq");
            screen.resetAnchor();
            if (choice == 'p') {
                levelNumber = 1;
                score = 0;
                lives = 3;
                state = GameState::Playing;
            } else {
                state = GameState::Quit;
            }
            break;
        }
        case GameState::Playing: {
            Level level;
            string error;
            string path = dir + (levelNumber == 1 ? "/level1.txt" : "/level2.txt");
            if (!loadLevel(path, level, error)) {
                cerr << error << '\n';
                return 1;
            }
            PlayResult result = playLevel(level, levelNumber, score, lives, screen);
            if (result == PlayResult::Quit) state = GameState::Menu;
            else if (result == PlayResult::Lost) state = GameState::GameOver;
            else {
                score += LEVEL_POINTS;
                if (levelNumber == 1) {
                    ++levelNumber;
                    state = GameState::Playing;
                } else state = GameState::YouWin;
            }
            break;
        }
        case GameState::GameOver:
        case GameState::YouWin: {
            ostringstream out;
            out << (state == GameState::YouWin ? "You win!" : "Game over.")
                << "\nFinal score: " << score << "\n\nR: Play again   M: Menu   Q: Quit\n";
            screen.present(out.str());
            char choice = readChoice("rmq");
            screen.resetAnchor();
            if (choice == 'r') {
                levelNumber = 1;
                score = 0;
                lives = 3;
                state = GameState::Playing;
            } else if (choice == 'm') state = GameState::Menu;
            else state = GameState::Quit;
            break;
        }
        case GameState::Quit:
            break;
        }
    }
    cout << '\n';
    return 0;
}
