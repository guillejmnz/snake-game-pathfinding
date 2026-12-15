#include "Pathfinder.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <utility>

namespace {
constexpr int NoParent = -1;

// Cells the search may not enter: every body segment except the head.
std::vector<bool> BodyMask(const Grid& grid, const std::deque<Cell>& body)
{
    std::vector<bool> blocked(static_cast<std::size_t>(grid.CellCount()), false);
    for (Cell segment : body) {
        if (grid.Contains(segment)) {
            blocked[grid.Index(segment)] = true;
        }
    }
    blocked[grid.Index(body.front())] = false;
    return blocked;
}

bool CanEnter(const Grid& grid, const std::vector<bool>& blocked, Cell cell)
{
    return grid.Contains(cell) && !grid.IsObstacle(cell) && !blocked[grid.Index(cell)];
}

std::vector<Cell> FollowParents(const Grid& grid, const std::vector<int>& parents, int end)
{
    std::vector<Cell> cells;
    for (int index = end; index != NoParent; index = parents[index]) {
        cells.push_back(grid.FromIndex(index));
    }
    std::reverse(cells.begin(), cells.end());
    return cells;
}

bool HasUsableStart(const Grid& grid, const std::deque<Cell>& body)
{
    return !body.empty() && grid.Contains(body.front()) && !grid.IsObstacle(body.front());
}
}

Route Pathfinder::FindCheapestRoute(const Grid& grid, const std::deque<Cell>& body, Cell heading,
                                    const std::vector<Cell>& targets)
{
    if (!HasUsableStart(grid, body)) {
        return {};
    }

    const Cell start = body.front();
    const std::vector<bool> blocked = BodyMask(grid, body);
    std::vector<bool> isTarget(static_cast<std::size_t>(grid.CellCount()), false);
    bool anyTarget = false;
    for (Cell target : targets) {
        if (CanEnter(grid, blocked, target)) {
            isTarget[grid.Index(target)] = true;
            anyTarget = true;
        }
    }
    if (!anyTarget) {
        return {};
    }

    // best[i] is the lowest known total cost from the head to cell i.
    constexpr int Unreached = std::numeric_limits<int>::max();
    std::vector<int> best(static_cast<std::size_t>(grid.CellCount()), Unreached);
    std::vector<int> parents(static_cast<std::size_t>(grid.CellCount()), NoParent);

    // Min-priority queue of (total cost, cell index): the cheapest cell comes out first.
    using Entry = std::pair<int, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> frontier;
    const int startIndex = grid.Index(start);
    best[startIndex] = 0;
    frontier.push({0, startIndex});

    while (!frontier.empty()) {
        const auto [cost, index] = frontier.top();
        frontier.pop();
        if (cost > best[index]) {
            continue; // A cheaper entry for this cell was already processed.
        }
        // Costs are positive, so the first target taken from the queue is the
        // cheapest target and its cost is final.
        if (isTarget[index]) {
            return {FollowParents(grid, parents, index), cost};
        }

        const Cell current = grid.FromIndex(index);
        for (Cell direction : Direction::Cardinal) {
            if (current == start && direction == -heading) {
                continue;
            }
            const Cell next = current + direction;
            if (!CanEnter(grid, blocked, next)) {
                continue;
            }
            const int nextIndex = grid.Index(next);
            const int nextCost = cost + grid.Cost(next); // Pay for the entered cell.
            if (nextCost < best[nextIndex]) {
                best[nextIndex] = nextCost;
                parents[nextIndex] = index;
                frontier.push({nextCost, nextIndex});
            }
        }
    }
    return {};
}

Route Pathfinder::FindFewestMovesRoute(const Grid& grid, const std::deque<Cell>& body, Cell heading,
                                       Cell target)
{
    if (!HasUsableStart(grid, body)) {
        return {};
    }

    const Cell start = body.front();
    const std::vector<bool> blocked = BodyMask(grid, body);
    if (!CanEnter(grid, blocked, target)) {
        return {};
    }

    std::vector<bool> visited(static_cast<std::size_t>(grid.CellCount()), false);
    std::vector<int> parents(static_cast<std::size_t>(grid.CellCount()), NoParent);
    std::queue<Cell> frontier;
    visited[grid.Index(start)] = true;
    frontier.push(start);

    while (!frontier.empty()) {
        const Cell current = frontier.front();
        frontier.pop();
        if (current == target) {
            std::vector<Cell> cells = FollowParents(grid, parents, grid.Index(current));
            const int cost = RouteCost(grid, cells);
            return {std::move(cells), cost};
        }

        for (Cell direction : Direction::Cardinal) {
            if (current == start && direction == -heading) {
                continue;
            }
            const Cell next = current + direction;
            if (!CanEnter(grid, blocked, next) || visited[grid.Index(next)]) {
                continue;
            }
            visited[grid.Index(next)] = true;
            parents[grid.Index(next)] = grid.Index(current);
            frontier.push(next);
        }
    }
    return {};
}

int Pathfinder::RouteCost(const Grid& grid, const std::vector<Cell>& cells)
{
    int cost = 0;
    for (std::size_t index = 1; index < cells.size(); ++index) {
        cost += grid.Cost(cells[index]);
    }
    return cost;
}
