#pragma once

#include "Grid.h"

#include <deque>
#include <vector>

struct Route {
    // Head first, target last. Empty when no route exists.
    std::vector<Cell> cells;
    // Sum of the costs of the entered cells. The starting cell is not counted.
    int cost = 0;

    bool Found() const { return !cells.empty(); }
    int Moves() const { return cells.empty() ? 0 : static_cast<int>(cells.size()) - 1; }
};

// Route search on the weighted grid. Inputs are plain data, independent of Raylib.
// `body` is ordered head first. The head is the start; every other segment,
// including the tail, is an obstacle. The first move may not reverse `heading`.
class Pathfinder {
public:
    // Dijkstra's algorithm: the route with the lowest total cost to whichever
    // target is cheapest to reach.
    static Route FindCheapestRoute(const Grid& grid, const std::deque<Cell>& body, Cell heading,
                                   const std::vector<Cell>& targets);

    // Breadth-first search: the route with the fewest moves, ignoring costs.
    // The game only uses it to show what the cheapest route is compared against.
    static Route FindFewestMovesRoute(const Grid& grid, const std::deque<Cell>& body, Cell heading,
                                      Cell target);

    static int RouteCost(const Grid& grid, const std::vector<Cell>& cells);
};
