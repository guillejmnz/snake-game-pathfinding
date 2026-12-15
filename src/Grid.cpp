#include "Grid.h"

#include <algorithm>
#include <cstdlib>

namespace {
struct Barrier {
    Cell start;
    bool vertical;
    int length;
};

// Layout on the 32 x 30 reference board.
constexpr std::array<Barrier, 4> ReferenceBarriers{{
    {{9, 4}, true, 9},
    {{17, 8}, false, 9},
    {{22, 17}, true, 9},
    {{6, 23}, false, 9},
}};
constexpr std::array<Cell, 4> ReferenceHotzones{{{16, 15}, {25, 13}, {4, 5}, {17, 26}}};

int Scale(int value, int actual, int reference)
{
    return value * actual / reference;
}
}

Grid::Grid(GridSize size)
    : Grid(size, true)
{
}

Grid Grid::Empty(GridSize size)
{
    return Grid(size, false);
}

Grid::Grid(GridSize size, bool withLayout)
    : m_columns(std::max(size.columns, 1))
    , m_rows(std::max(size.rows, 1))
    , m_obstacles(static_cast<std::size_t>(m_columns * m_rows), false)
    , m_costs(static_cast<std::size_t>(m_columns * m_rows), NormalCost)
{
    if (!withLayout) {
        return;
    }

    const auto [refColumns, refRows] = ReferenceSize;
    for (const Barrier& barrier : ReferenceBarriers) {
        const Cell start{Scale(barrier.start.x, m_columns, refColumns),
                         Scale(barrier.start.y, m_rows, refRows)};
        const int length = std::max(2, barrier.vertical ? Scale(barrier.length, m_rows, refRows)
                                                        : Scale(barrier.length, m_columns, refColumns));
        const Cell step = barrier.vertical ? Direction::Down : Direction::Right;
        Cell cell = start;
        for (int offset = 0; offset < length; ++offset, cell = cell + step) {
            SetObstacle(cell, true);
        }
    }

    for (Cell center : ReferenceHotzones) {
        AddHotzone({Scale(center.x, m_columns, refColumns), Scale(center.y, m_rows, refRows)},
                   HottestCost);
    }
}

int Grid::Columns() const
{
    return m_columns;
}

int Grid::Rows() const
{
    return m_rows;
}

int Grid::CellCount() const
{
    return m_columns * m_rows;
}

bool Grid::Contains(Cell cell) const
{
    return cell.x >= 0 && cell.x < m_columns && cell.y >= 0 && cell.y < m_rows;
}

int Grid::Index(Cell cell) const
{
    return cell.y * m_columns + cell.x;
}

Cell Grid::FromIndex(int index) const
{
    return {index % m_columns, index / m_columns};
}

bool Grid::IsObstacle(Cell cell) const
{
    return Contains(cell) && m_obstacles[Index(cell)];
}

int Grid::Cost(Cell cell) const
{
    return Contains(cell) ? m_costs[Index(cell)] : NormalCost;
}

const std::vector<Cell>& Grid::HotzoneCenters() const
{
    return m_hotzoneCenters;
}

void Grid::SetObstacle(Cell cell, bool obstacle)
{
    if (Contains(cell)) {
        m_obstacles[Index(cell)] = obstacle;
    }
}

void Grid::SetCost(Cell cell, int cost)
{
    if (Contains(cell)) {
        m_costs[Index(cell)] = std::clamp(cost, NormalCost, HottestCost);
    }
}

void Grid::AddHotzone(Cell center, int peakCost)
{
    if (!Contains(center)) {
        return;
    }
    m_hotzoneCenters.push_back(center);
    for (int index = 0; index < CellCount(); ++index) {
        const Cell cell = FromIndex(index);
        const int distance = std::abs(cell.x - center.x) + std::abs(cell.y - center.y);
        const int cost = std::clamp(peakCost - distance, NormalCost, HottestCost);
        // Overlapping hotzones keep the higher cost.
        m_costs[index] = std::max(m_costs[index], cost);
    }
}
