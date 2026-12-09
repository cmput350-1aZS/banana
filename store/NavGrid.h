#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <queue>
#include <random>
#include <vector>

// The store floor as a grid of squares for NPC route-finding, matching assets/store.map. blocked
// has one flag per square, row after row: (col, row) is blocked[row * cols + col].
struct NavGrid {
    int cols = 31;
    int rows = 26;
    float originX = 32;   // world px where column 0 starts
    float originY = 256;  // world px where row 0 starts
    float tile = 64;      // width and height of one square, in px
    std::vector<bool> blocked;
    // Every open square's index in blocked. Goals are picked from it, so never a shelf square.
    std::vector<int> open;

    // The index of the square a world pixel is on. The pixel must be on the floor.
    int SquareAt(float x, float y) const {
        int col = static_cast<int>(std::floor((x - originX) / tile));
        int row = static_cast<int>(std::floor((y - originY) / tile));
        return row * cols + col;
    }

    float MiddleX(int square) const { return originX + (square % cols) * tile + tile / 2; }
    float MiddleY(int square) const { return originY + (square / cols) * tile + tile / 2; }

    // A random open square's index. random is the caller's generator; open must not be empty.
    int RandomOpen(std::mt19937& random) const {
        std::uniform_int_distribution<std::size_t> pick(0, open.size() - 1);
        return open[pick(random)];
    }

    // Whether nothing blocks the straight line between two floor pixels. It checks a point every
    // half square (32 px), so none can step over a whole blocked square. The end squares are
    // skipped: a square only partly covered by a shelf is blocked, but a character can still
    // stand in its open part.
    bool LineClear(float x0, float y0, float x1, float y1) const {
        float length = std::hypot(x1 - x0, y1 - y0);
        int startSquare = SquareAt(x0, y0);
        int endSquare = SquareAt(x1, y1);
        int points = static_cast<int>(length / (tile / 2));
        for (int i = 1; i <= points; i++) {
            float along = i * (tile / 2) / length;
            int square = SquareAt(x0 + (x1 - x0) * along, y0 + (y1 - y0) * along);
            if (square != startSquare && square != endSquare && blocked[square]) {
                return false;
            }
        }
        return true;
    }

    // The shortest route from square start to goal, found with A*: f = g + h, where g is the steps
    // from start and h is columns + rows apart, which ignores shelves so it never overestimates.
    // The route runs start to goal and is empty if goal can't be reached.
    std::vector<int> FindRoute(int start, int goal) const {
        int goalCol = goal % cols;
        int goalRow = goal / cols;
        std::vector<int> steps(blocked.size(), -1);
        steps[start] = 0;

        // cameFrom[i] is the square the flood reached square i from; -1 means not reached yet.
        std::vector<int> cameFrom(blocked.size(), -1);
        // Reached but not yet expanded, as (score, square); top() is the lowest score.
        std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>,
                            std::greater<std::pair<int, int>>>
            waiting;

        int startCol = start % cols;
        int startRow = start / cols;

        cameFrom[start] = start;
        int startScore = std::abs(startCol - goalCol) + std::abs(startRow - goalRow);
        waiting.push({startScore, start});

        while (!waiting.empty()) {
            int current = waiting.top().second;
            waiting.pop();
            if (current == goal) {
                break;
            }

            int col = current % cols;
            int row = current / cols;
            // -1 marks a neighbour past the edge; without the checks, left of column 0 would wrap
            // to the last column of the row above.
            int neighbours[4] = {
                row > 0 ? current - cols : -1,         // up
                row < rows - 1 ? current + cols : -1,  // down
                col > 0 ? current - 1 : -1,            // left
                col < cols - 1 ? current + 1 : -1,     // right
            };

            int newSteps = steps[current] + 1;
            for (int next : neighbours) {
                // Never reached, or reached before by a longer way: this way is better.
                if (next != -1 && !blocked[next] && (steps[next] == -1 || newSteps < steps[next])) {
                    cameFrom[next] = current;
                    steps[next] = newSteps;
                    int nextCol = next % cols;
                    int nextRow = next / cols;
                    int nextScore = newSteps + std::abs(nextCol - goalCol) + std::abs(nextRow - goalRow);
                    waiting.push({nextScore, next});
                }
            }
        }

        std::vector<int> route;
        if (cameFrom[goal] == -1) {
            return route;
        }
        // Walk back from goal to start, then flip the list so it runs start -> goal.
        for (int square = goal; square != start; square = cameFrom[square]) {
            route.push_back(square);
        }
        route.push_back(start);
        std::reverse(route.begin(), route.end());
        return route;
    }
};
