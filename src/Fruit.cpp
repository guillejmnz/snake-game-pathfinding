#include "Fruit.h"

#include <vector>

bool Fruit::Spawn(const Grid& grid, const std::deque<Cell>& segments, std::optional<Cell> avoid)
{
    std::vector<bool> occupied(static_cast<std::size_t>(grid.CellCount()), false);
    for (Cell cell : segments) {
        if (grid.Contains(cell)) {
            occupied[grid.Index(cell)] = true;
        }
    }
    if (avoid && grid.Contains(*avoid)) {
        occupied[grid.Index(*avoid)] = true;
    }

    std::vector<Cell> freeCells;
    freeCells.reserve(static_cast<std::size_t>(grid.CellCount()));
    for (int index = 0; index < grid.CellCount(); ++index) {
        const Cell cell = grid.FromIndex(index);
        if (!occupied[index] && !grid.IsObstacle(cell)) {
            freeCells.push_back(cell);
        }
    }

    if (freeCells.empty()) {
        m_position.reset();
        return false;
    }

    const int last = static_cast<int>(freeCells.size()) - 1;
    m_position = freeCells[std::uniform_int_distribution<int>(0, last)(m_random)];
    return true;
}

void Fruit::Place(Cell cell)
{
    m_position = cell;
}

void Fruit::Clear()
{
    m_position.reset();
}

std::optional<Cell> Fruit::Position() const
{
    return m_position;
}
