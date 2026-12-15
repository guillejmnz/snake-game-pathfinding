#include "DemoScenarios.h"

#include <cstdlib>
#include <limits>

namespace {
bool AllFree(const Grid& grid, const std::deque<Cell>& cells)
{
    for (Cell cell : cells) {
        if (!grid.Contains(cell) || grid.IsObstacle(cell)) {
            return false;
        }
    }
    return true;
}

std::optional<DemoScenario> MakeBlockedFruit(const Grid& grid, Cell fruit)
{
    const int x = fruit.x;
    const int y = fruit.y;
    // The head sits two cells left of the fruit, facing away from it. The body
    // wraps the eight cells around the fruit, ending at the bottom-left corner.
    DemoScenario scenario{
        {{x - 2, y}, {x - 1, y}, {x - 1, y - 1}, {x, y - 1}, {x + 1, y - 1},
         {x + 1, y}, {x + 1, y + 1}, {x, y + 1}, {x - 1, y + 1}},
        Direction::Left,
        fruit,
    };
    std::deque<Cell> needed = scenario.body;
    needed.push_back(fruit);
    needed.push_back({x - 3, y}); // At least one free move for the fallback.
    if (!AllFree(grid, needed)) {
        return std::nullopt;
    }
    return scenario;
}
}

namespace DemoScenarios {
std::optional<DemoScenario> CheapestVersusShortest(const Grid& grid)
{
    if (grid.HotzoneCenters().empty()) {
        return std::nullopt;
    }
    const Cell center = grid.HotzoneCenters().front();
    DemoScenario scenario{
        {{center.x - 5, center.y}, {center.x - 6, center.y}, {center.x - 7, center.y}},
        Direction::Right,
        {center.x + 5, center.y},
    };
    std::deque<Cell> needed = scenario.body;
    needed.push_back(scenario.fruit);
    if (!AllFree(grid, needed)) {
        return std::nullopt;
    }
    return scenario;
}

std::optional<DemoScenario> BlockedFruit(const Grid& grid)
{
    // Use the valid fruit cell closest to the middle of the board.
    const Cell middle{grid.Columns() / 2, grid.Rows() / 2};
    std::optional<DemoScenario> best;
    int bestDistance = std::numeric_limits<int>::max();
    for (int index = 0; index < grid.CellCount(); ++index) {
        const Cell fruit = grid.FromIndex(index);
        const int distance = std::abs(fruit.x - middle.x) + std::abs(fruit.y - middle.y);
        if (distance >= bestDistance) {
            continue;
        }
        if (auto scenario = MakeBlockedFruit(grid, fruit)) {
            best = std::move(scenario);
            bestDistance = distance;
        }
    }
    return best;
}
}
