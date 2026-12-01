#include "Pathfinder.h"

#include <algorithm>
#include <array>
#include <queue>

std::vector<Cell> Pathfinder::FindPath(const Grid& grid, const std::deque<Cell>& segments,
                                       Cell heading, Cell destination)
{
    if (segments.empty() || !Grid::Contains(segments.front()) || !Grid::Contains(destination)
        || grid.IsObstacle(segments.front()) || grid.IsObstacle(destination)) {
        return {};
    }

    const Cell start = segments.front();
    const int startIndex = Grid::Index(start);
    std::array<bool, Grid::CellCount> occupied{};
    for (Cell segment : segments) {
        if (Grid::Contains(segment)) {
            occupied[Grid::Index(segment)] = true;
        }
    }
    occupied[startIndex] = false;

    std::array<bool, Grid::CellCount> visited{};
    std::array<int, Grid::CellCount> parents{};
    std::queue<Cell> frontier;
    visited[startIndex] = true;
    parents[startIndex] = -1;
    frontier.push(start);

    while (!frontier.empty()) {
        const Cell current = frontier.front();
        frontier.pop();
        const int currentIndex = Grid::Index(current);
        if (current == destination) {
            std::vector<Cell> path;
            for (int index = currentIndex; index != -1; index = parents[index]) {
                path.push_back(Grid::FromIndex(index));
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        for (Cell direction : Direction::Cardinal) {
            const Cell next = current + direction;
            if ((current == start && direction == -heading) || !Grid::Contains(next)
                || grid.IsObstacle(next)) {
                continue;
            }

            const int nextIndex = Grid::Index(next);
            if (occupied[nextIndex] || visited[nextIndex]) {
                continue;
            }

            visited[nextIndex] = true;
            parents[nextIndex] = currentIndex;
            frontier.push(next);
        }
    }
    return {};
}
