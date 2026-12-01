#include "Fruit.h"

#include <array>

bool Fruit::Spawn(const Grid& grid, const std::deque<Cell>& segments)
{
    std::array<bool, Grid::CellCount> occupied{};
    for (Cell cell : segments) {
        occupied[Grid::Index(cell)] = true;
    }

    std::array<Cell, Grid::CellCount> freeCells{};
    int freeCount = 0;
    for (int index = 0; index < Grid::CellCount; ++index) {
        const Cell cell = Grid::FromIndex(index);
        if (!occupied[index] && !grid.IsObstacle(cell)) {
            freeCells[freeCount++] = cell;
        }
    }

    if (freeCount == 0) {
        m_position.reset();
        return false;
    }

    const int picked = std::uniform_int_distribution<int>(0, freeCount - 1)(m_random);
    m_position = freeCells[picked];
    return true;
}

std::optional<Cell> Fruit::Position() const
{
    return m_position;
}
