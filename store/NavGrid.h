#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <queue>
#include <random>
#include <vector>

// The store floor as a chessboard of squares, for NPC route-finding. The numbers match
// assets/store.map ("origin 32 256 tile 64 64 size 31 26"). blocked holds one flag per square,
// row after row, so the square at (col, row) is blocked[row * cols + col]. main fills blocked
// once at scene start.
struct NavGrid {
    int cols = 31;
    int rows = 26;
    float originX = 32;   // world pixel where column 0 starts
    float originY = 256;  // world pixel where row 0 starts
    float tile = 64;      // width and height of one square, in pixels
    std::vector<bool> blocked;
    // Every open square, as its position in blocked (row * cols + col). Shoppers pick a random
    // entry as their next goal, so they never pick a shelf square.
    std::vector<int> open;

    // The square a world pixel is on, as its position in blocked. The pixel must be on the floor.
    int SquareAt(float x, float y) const {
        int col = static_cast<int>(std::floor((x - originX) / tile));
        int row = static_cast<int>(std::floor((y - originY) / tile));
        return row * cols + col;
    }

    // The world pixel in the middle of a square.
    float MiddleX(int square) const { return originX + (square % cols) * tile + tile / 2; }
    float MiddleY(int square) const { return originY + (square / cols) * tile + tile / 2; }

    // A random open square, as its position in blocked. random is the caller's generator, like
    // BananaRespawnSystem's mRandom. open must not be empty.
    int RandomOpen(std::mt19937& random) const {
        std::uniform_int_distribution<std::size_t> pick(0, open.size() - 1);
        return open[pick(random)];
    }

    // Whether nothing blocks the straight line from (x0, y0) to (x1, y1), two floor pixels. It
    // puts a check point every half square (32 px) along the line and asks whether its square is
    // blocked. Half a square apart, the points can't step over a whole blocked square. The two
    // end squares are skipped: a square only partly covered by a shelf is blocked, yet a
    // character can still stand in its open part, and it shouldn't hide them.
    bool LineClear(float x0, float y0, float x1, float y1) const {
        float length = std::hypot(x1 - x0, y1 - y0);
        int startSquare = SquareAt(x0, y0);
        int endSquare = SquareAt(x1, y1);
        int points = static_cast<int>(length / (tile / 2));
        for (int i = 1; i <= points; i++) {
            float along = i * (tile / 2) / length;  // how far along the line, 0 to 1
            int square = SquareAt(x0 + (x1 - x0) * along, y0 + (y1 - y0) * along);
            if (square != startSquare && square != endSquare && blocked[square]) {
                return false;
            }
        }
        return true;
    }

    // The shortest route from square start to square goal (positions in blocked), found with A*.
    // Each reached square gets a score f = g + h: g is the steps taken from start, h is a guess
    // of the steps left (columns apart + rows apart, ignoring shelves, so it never guesses too
    // many). The waiting square with the lowest f spreads next, so the search heads toward goal.
    // Each square remembers where it was reached from, and the route is traced back from goal.
    // The route starts with start and ends with goal. It is empty if goal can't be reached.
    std::vector<int> FindRoute(int start, int goal) const {
        int goalCol = goal % cols;
        int goalRow = goal / cols;
        std::vector<int> steps(blocked.size(), -1);
        steps[start] = 0;

        // cameFrom[i] is the square the flood reached square i from; -1 means not reached yet.
        std::vector<int> cameFrom(blocked.size(), -1);
        // Reached but not spread from yet, as (score, square) pairs; top() is the lowest score.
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
            // The 4 neighbours, or -1 past the board's edge. Without the edge checks, "left of
            // column 0" would wrap around to the last column of the row above.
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
            return route;  // the flood never reached goal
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
