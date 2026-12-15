#include "AutoPilot.h"

#include <algorithm>
#include <queue>

namespace {
// Counts the free cells reachable from `start` after the snake moves there.
// Used to prefer fallback moves that do not trap the snake in a small pocket.
int CountReachable(const Grid& grid, const Snake& snake, Cell start, bool growing)
{
    std::vector<bool> blocked(static_cast<std::size_t>(grid.CellCount()), false);
    const auto& body = snake.Body();
    const std::size_t occupied = growing ? body.size() : body.size() - 1; // The tail moves away.
    for (std::size_t index = 0; index < occupied; ++index) {
        blocked[grid.Index(body[index])] = true;
    }

    int count = 0;
    std::queue<Cell> frontier;
    blocked[grid.Index(start)] = true;
    frontier.push(start);
    while (!frontier.empty()) {
        const Cell current = frontier.front();
        frontier.pop();
        ++count;
        for (Cell direction : Direction::Cardinal) {
            const Cell next = current + direction;
            if (grid.Contains(next) && !grid.IsObstacle(next) && !blocked[grid.Index(next)]) {
                blocked[grid.Index(next)] = true;
                frontier.push(next);
            }
        }
    }
    return count;
}

// A legal move that does not collide on this step, preferring the most open space,
// then the cheaper cell. Empty when every move collides.
std::optional<Cell> ChooseSafeMove(const Grid& grid, const Snake& snake, const std::vector<Cell>& targets)
{
    std::optional<Cell> bestDirection;
    int bestSpace = -1;
    int bestCost = 0;
    for (Cell direction : Direction::Cardinal) {
        if (direction == -snake.Heading()) {
            continue;
        }
        const Cell next = snake.Head() + direction;
        if (!grid.Contains(next) || grid.IsObstacle(next)) {
            continue;
        }
        const bool growing = std::find(targets.begin(), targets.end(), next) != targets.end();
        if (snake.HitsBody(next, growing)) {
            continue;
        }
        const int space = CountReachable(grid, snake, next, growing);
        const int cost = grid.Cost(next);
        if (space > bestSpace || (space == bestSpace && cost < bestCost)) {
            bestDirection = direction;
            bestSpace = space;
            bestCost = cost;
        }
    }
    return bestDirection;
}
}

AiDecision AutoPilot::Decide(const Grid& grid, const Snake& snake, const std::vector<Cell>& targets)
{
    AiDecision decision;
    decision.route = Pathfinder::FindCheapestRoute(grid, snake.Body(), snake.Heading(), targets);
    if (decision.route.Moves() > 0) {
        const Cell next = decision.route.cells[1];
        decision.direction = Cell{next.x - snake.Head().x, next.y - snake.Head().y};
        return decision;
    }

    decision.usedFallback = true;
    decision.direction = ChooseSafeMove(grid, snake, targets);
    return decision;
}
