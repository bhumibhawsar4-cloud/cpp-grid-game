#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <queue>
#include <random>
#include <string>
#include <utility>
#include <vector>
using namespace std;

const int SIZE = 10;

struct Obstacle {
    int x;
    int y;
    char symbol = '#';
};

enum class MoveResult { Moved, Outside, Collision };

class Player {
    int x = 0;
    int y = 0;

public:
    int getX() const { return x; }
    int getY() const { return y; }

    MoveResult move(int dx, int dy, const vector<Obstacle>& obstacles) {
        int nextX = x + dx;
        int nextY = y + dy;

        if (nextX < 0 || nextX >= SIZE || nextY < 0 || nextY >= SIZE) {
            return MoveResult::Outside;
        }

        for (const auto& obstacle : obstacles) {
            if (nextX == obstacle.x && nextY == obstacle.y) {
                return MoveResult::Collision;
            }
        }

        x = nextX;
        y = nextY;
        return MoveResult::Moved;
    }
};

// Check that a route from the start to the goal is still open.
bool hasPath(const vector<Obstacle>& obstacles, int goalX, int goalY) {
    vector<vector<bool>> blocked(SIZE, vector<bool>(SIZE, false));
    for (const auto& obstacle : obstacles) {
        blocked[obstacle.y][obstacle.x] = true;
    }

    queue<pair<int, int>> cells;
    cells.push({0, 0});
    blocked[0][0] = true;
    const int dx[] = {0, 0, -1, 1};
    const int dy[] = {-1, 1, 0, 0};

    while (!cells.empty()) {
        int x = cells.front().first;
        int y = cells.front().second;
        cells.pop();

        if (x == goalX && y == goalY) return true;

        for (int i = 0; i < 4; ++i) {
            int nx = x + dx[i];
            int ny = y + dy[i];
            if (nx >= 0 && nx < SIZE && ny >= 0 && ny < SIZE && !blocked[ny][nx]) {
                blocked[ny][nx] = true;
                cells.push({nx, ny});
            }
        }
    }
    return false;
}

vector<Obstacle> generateObstacles(const Player& player, int goalX, int goalY) {
    vector<pair<int, int>> positions;
    for (int y = 0; y < SIZE; ++y) {
        for (int x = 0; x < SIZE; ++x) {
            if ((x == player.getX() && y == player.getY()) || (x == goalX && y == goalY)) {
                continue;
            }
            positions.push_back({x, y});
        }
    }

    mt19937 randomEngine(random_device{}());
    uniform_int_distribution<int> count(5, 8);
    int obstacleCount = count(randomEngine);
    vector<Obstacle> obstacles;
    do {
        shuffle(positions.begin(), positions.end(), randomEngine);
        obstacles.clear();
        for (int i = 0; i < obstacleCount; ++i) {
            obstacles.push_back({positions[i].first, positions[i].second, '#'});
        }
    } while (!hasPath(obstacles, goalX, goalY));

    return obstacles;
}

void draw(const Player& player, const vector<Obstacle>& obstacles, int goalX, int goalY) {
    vector<vector<char>> grid(SIZE, vector<char>(SIZE, '.'));
    grid[goalY][goalX] = 'G';
    for (const auto& obstacle : obstacles) {
        grid[obstacle.y][obstacle.x] = obstacle.symbol;
    }
    grid[player.getY()][player.getX()] = '@';

    for (const auto& row : grid) {
        for (char cell : row) cout << cell << ' ';
        cout << '\n';
    }
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

int main() {
    Player player;
    const int goalX = SIZE - 1;
    const int goalY = SIZE - 1;
    vector<Obstacle> obstacles = generateObstacles(player, goalX, goalY);
    int lives = 3;
    int moves = 0;
    bool won = false;
    bool quit = false;
    string message;

    cout << "Reach G to win. Avoid # obstacles.\n"
         << "W = up, S = down, A = left, D = right, Q = quit.\n"
         << "Press Enter after each key. You have 3 lives.\n"
         << "Press Enter to start...";
    cin.get();

    while (!won && lives > 0 && !quit) {
        clearScreen();
        draw(player, obstacles, goalX, goalY);
        cout << "Lives: " << lives << "  Moves: " << moves << '\n';
        if (!message.empty()) cout << message << '\n';
        message.clear();
        cout << "Enter w/a/s/d or q: ";

        char input;
        if (!(cin >> input)) break;
        int dx = 0;
        int dy = 0;
        switch (input) {
            case 'w': case 'W': dy = -1; break;
            case 's': case 'S': dy = 1; break;
            case 'a': case 'A': dx = -1; break;
            case 'd': case 'D': dx = 1; break;
            case 'q': case 'Q': quit = true; continue;
            default: message = "Invalid key."; continue;
        }

        MoveResult result = player.move(dx, dy, obstacles);
        if (result == MoveResult::Collision) {
            --lives;
            message = "Obstacle hit! You lost a life.";
        } else if (result == MoveResult::Outside) {
            message = "You cannot leave the grid.";
        } else {
            ++moves;
            won = player.getX() == goalX && player.getY() == goalY;
        }
    }

    clearScreen();
    draw(player, obstacles, goalX, goalY);
    cout << "Lives: " << lives << "  Moves: " << moves << '\n';
    if (won) cout << "You reached the goal. You win!\n";
    else if (lives == 0) cout << "Game over. You lost all your lives.\n";
    else cout << "Game ended.\n";
    return 0;
}
