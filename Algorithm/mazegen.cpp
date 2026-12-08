#include "mazegen.hpp"

#include <iostream>
#include <random>
#include <vector>

// Definitions of the arrays declared in mazegen.hpp
int maze[SIZE][SIZE];
int finalMaze[FINAL_SIZE][FINAL_SIZE];

namespace {

bool blockVisited[BLOCKS][BLOCKS] = {};
bool cellVisited[BLOCKS][BLOCKS][4] = {};

std::mt19937 rng(std::random_device{}());

// Generate a random integer in the inclusive range [low, high].
int randomInt(int low, int high) {
    std::uniform_int_distribution<int> dist(low, high);
    return dist(rng);
}

// Shuffle four directions.
void shuffleFour(int a[4]) {
    for (int i = 3; i > 0; i--) {
        int j = randomInt(0, i);
        int temp = a[i];
        a[i] = a[j];
        a[j] = temp;
    }
}

// Generate paths inside one block.
void buildInsideBlock(int br, int bc, int currentCell) {
    cellVisited[br][bc][currentCell] = true;

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    int directions[4] = {0, 1, 2, 3};

    shuffleFour(directions);

    int localRow = currentCell / 2;
    int localCol = currentCell % 2;

    for (int i = 0; i < 4; i++) {
        int d = directions[i];

        int nextRow = localRow + dr[d];
        int nextCol = localCol + dc[d];

        if (nextRow < 0 || nextRow >= 2 ||
            nextCol < 0 || nextCol >= 2) {
            continue;
        }

        int nextCell = nextRow * 2 + nextCol;

        if (cellVisited[br][bc][nextCell]) {
            continue;
        }

        int r1 = br * 4 + localRow * 2;
        int c1 = bc * 4 + localCol * 2;

        int r2 = br * 4 + nextRow * 2;
        int c2 = bc * 4 + nextCol * 2;

        // Open the wall between the two cells.
        maze[(r1 + r2) / 2][(c1 + c2) / 2] = 0;

        buildInsideBlock(br, bc, nextCell);
    }
}

// Connect neighbouring blocks.
void openBlockPassage(int br, int bc, int direction, int exitCell) {
    int r = br * 4 + (exitCell / 2) * 2;
    int c = bc * 4 + (exitCell % 2) * 2;

    if (direction == 0) {
        maze[r - 1][c] = 0;
    } else if (direction == 1) {
        maze[r + 1][c] = 0;
    } else if (direction == 2) {
        maze[r][c - 1] = 0;
    } else {
        maze[r][c + 1] = 0;
    }
}

// Explore the outer 4 x 4 block arrangement.
void generateBlocks(int br, int bc, int entryCell) {
    blockVisited[br][bc] = true;

    // Generate the internal 2 x 2 maze.
    buildInsideBlock(br, bc, entryCell);

    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};

    while (true) {
        std::vector<int> neighbours;

        // Find unexplored neighbouring blocks.
        for (int d = 0; d < 4; d++) {
            int nbr = br + dr[d];
            int nbc = bc + dc[d];

            if (nbr < 0 || nbr >= BLOCKS ||
                nbc < 0 || nbc >= BLOCKS) {
                continue;
            }

            if (!blockVisited[nbr][nbc]) {
                neighbours.push_back(d);
            }
        }

        // Backtrack when there are no unexplored neighbours.
        if (neighbours.empty()) {
            return;
        }

        // Select a random unexplored neighbour.
        int choice = randomInt(0, static_cast<int>(neighbours.size()) - 1);
        int d = neighbours[choice];

        int nbr = br + dr[d];
        int nbc = bc + dc[d];

        int side = randomInt(0, 1);
        int exitCell;
        int nextEntryCell;

        if (d == 0) {
            // UP
            exitCell = side;
            nextEntryCell = 2 + side;
        } else if (d == 1) {
            // DOWN
            exitCell = 2 + side;
            nextEntryCell = side;
        } else if (d == 2) {
            // LEFT
            exitCell = side * 2;
            nextEntryCell = side * 2 + 1;
        } else {
            // RIGHT
            exitCell = side * 2 + 1;
            nextEntryCell = side * 2;
        }

        // Open the connection between blocks.
        openBlockPassage(br, bc, d, exitCell);

        // Explore the selected neighbour.
        generateBlocks(nbr, nbc, nextEntryCell);
    }
}

// Remove dead ends by opening one neighbouring wall for each candidate.
void removeDeadEnds() {
    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};

    std::vector<std::pair<int, int>> candidates;

    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (maze[r][c] != 0) {
                continue;
            }

            std::vector<std::pair<int, int>> walls;

            for (int d = 0; d < 4; d++) {
                int nr = r + dr[d];
                int nc = c + dc[d];

                if (nr < 0 || nr >= SIZE ||
                    nc < 0 || nc >= SIZE) {
                    continue;
                }

                if (maze[nr][nc] == 1) {
                    walls.push_back({nr, nc});
                }
            }

            if (walls.size() >= 3) {
                candidates.push_back({r, c});
            }
        }
    }

    // Open one random wall for each candidate.
    for (const auto& cell : candidates) {
        int r = cell.first;
        int c = cell.second;

        std::vector<std::pair<int, int>> walls;

        for (int d = 0; d < 4; d++) {
            int nr = r + dr[d];
            int nc = c + dc[d];

            if (nr < 0 || nr >= SIZE ||
                nc < 0 || nc >= SIZE) {
                continue;
            }

            if (maze[nr][nc] == 1) {
                walls.push_back({nr, nc});
            }
        }

        if (walls.empty()) {
            continue;
        }

        int index = randomInt(0, static_cast<int>(walls.size()) - 1);
        int wr = walls[index].first;
        int wc = walls[index].second;

        maze[wr][wc] = 0;
    }
}

// Select the endpoint using the original last-column-first rule.
void selectEndPosition() {
    std::vector<std::pair<int, int>> candidates;
    int maxDistance = -1;

    // PRIORITY 1: Last column.
    for (int r = 0; r < SIZE; r++) {
        if (maze[r][SIZE - 1] == 0) {
            int distance = r + (SIZE - 1);

            if (distance > maxDistance) {
                maxDistance = distance;
                candidates.clear();
                candidates.push_back({r, SIZE - 1});
            } else if (distance == maxDistance) {
                candidates.push_back({r, SIZE - 1});
            }
        }
    }

    // PRIORITY 2: Last row, only if the last column has no path.
    if (candidates.empty()) {
        maxDistance = -1;

        for (int c = 0; c < SIZE; c++) {
            if (maze[SIZE - 1][c] == 0) {
                int distance = (SIZE - 1) + c;

                if (distance > maxDistance) {
                    maxDistance = distance;
                    candidates.clear();
                    candidates.push_back({SIZE - 1, c});
                } else if (distance == maxDistance) {
                    candidates.push_back({SIZE - 1, c});
                }
            }
        }
    }

    // Select the final endpoint.
    if (!candidates.empty()) {
        int index = randomInt(0, static_cast<int>(candidates.size()) - 1);
        int endRow = candidates[index].first;
        int endCol = candidates[index].second;

        maze[endRow][endCol] = 2;

        std::cout << "\nStart position: [0][0]";
        std::cout << "\nEnd position: [" << endRow << "][" << endCol << "]";
        std::cout << "\nMaximum Manhattan distance: " << maxDistance << "\n";
    } else {
        std::cout << "\nNo available ending position!\n";
    }
}

// Create the outer wall and mark the exit cell as 3.
void createOuterWall() {
    // Initialize the final maze with walls.
    for (int r = 0; r < FINAL_SIZE; r++) {
        for (int c = 0; c < FINAL_SIZE; c++) {
            finalMaze[r][c] = 1;
        }
    }

    // Copy the original maze into the inner area.
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            finalMaze[r + 1][c + 1] = maze[r][c];
        }
    }

    // Find the endpoint (value 2).
    int endRow = -1;
    int endCol = -1;

    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (maze[r][c] == 2) {
                endRow = r;
                endCol = c;
            }
        }
    }

    // Mark the adjacent outer boundary cell as 3.
    if (endRow != -1) {
        if (endCol == SIZE - 1) {
            // Right-side exit.
            finalMaze[endRow + 1][SIZE + 1] = 3;
        } else if (endRow == SIZE - 1) {
            // Bottom-side exit.
            finalMaze[SIZE + 1][endCol + 1] = 3;
        }
    }
}

} // namespace

// Public function: initialize and generate a fresh maze.
void generateMaze() {
    // Reset traversal state so generateMaze() can be called more than once.
    for (int br = 0; br < BLOCKS; br++) {
        for (int bc = 0; bc < BLOCKS; bc++) {
            blockVisited[br][bc] = false;

            for (int cell = 0; cell < 4; cell++) {
                cellVisited[br][bc][cell] = false;
            }
        }
    }

    // Initialize the original maze as walls.
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            maze[i][j] = 1;
        }
    }

    // Initialize all 16 blocks' four cell positions.
    for (int br = 0; br < BLOCKS; br++) {
        for (int bc = 0; bc < BLOCKS; bc++) {
            for (int cell = 0; cell < 4; cell++) {
                int r = br * 4 + (cell / 2) * 2;
                int c = bc * 4 + (cell % 2) * 2;
                maze[r][c] = 0;
            }
        }
    }

    // Generate maze.
    generateBlocks(0, 0, 0);

    // Remove dead ends.
    removeDeadEnds();

    // Mark starting position.
    maze[0][0] = 2;

    // Select ending position.
    selectEndPosition();

    // Add outer wall and mark the outer exit as 3.
    createOuterWall();
}

// Public function: print the final 17 x 17 maze.
void printFinalMaze() {
    std::cout << "\nFinal " << FINAL_SIZE << "x" << FINAL_SIZE << " Maze:\n\n";

    for (int r = 0; r < FINAL_SIZE; r++) {
        for (int c = 0; c < FINAL_SIZE; c++) {
            std::cout << finalMaze[r][c] << " ";
        }
        std::cout << '\n';
    }
}
