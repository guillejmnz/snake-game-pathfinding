#pragma once

#include <array>
#include <vector>

struct Cell {
    int x;
    int y;

    constexpr bool operator==(Cell other) const { return x == other.x && y == other.y; }
    constexpr bool operator!=(Cell other) const { return !(*this == other); }
    constexpr Cell operator+(Cell other) const { return {x + other.x, y + other.y}; }
    constexpr Cell operator-() const { return {-x, -y}; }
};

namespace Direction {
inline constexpr Cell Up{0, -1};
inline constexpr Cell Right{1, 0};
inline constexpr Cell Down{0, 1};
inline constexpr Cell Left{-1, 0};
inline constexpr std::array<Cell, 4> Cardinal{Up, Right, Down, Left};
}

struct GridSize {
    int columns;
    int rows;
};

// The board: its size, the static barriers and the traversal cost of every cell.
// Barriers and hotzones are laid out on a 32 x 30 reference board and scaled to the
// actual size, so every grid size gets the same layout and the same cost gradient.
class Grid {
public:
    static constexpr int NormalCost = 1;
    static constexpr int HottestCost = 5;
    static constexpr GridSize ReferenceSize{32, 30};

    explicit Grid(GridSize size = ReferenceSize);
    // A board with no barriers or hotzones, where every cell costs 1.
    static Grid Empty(GridSize size);

    int Columns() const;
    int Rows() const;
    int CellCount() const;

    bool Contains(Cell cell) const;
    int Index(Cell cell) const;
    Cell FromIndex(int index) const;

    bool IsObstacle(Cell cell) const;
    // Cost of entering the cell, from 1 (normal) to 5 (hottest).
    int Cost(Cell cell) const;
    const std::vector<Cell>& HotzoneCenters() const;

    void SetObstacle(Cell cell, bool obstacle);
    void SetCost(Cell cell, int cost);
    // Raises cells to (peak - Manhattan distance from center), so the cost drops by
    // one per orthogonal step until it reaches the normal cost.
    void AddHotzone(Cell center, int peakCost);

private:
    Grid(GridSize size, bool withLayout);

    int m_columns;
    int m_rows;
    std::vector<bool> m_obstacles;
    std::vector<int> m_costs;
    std::vector<Cell> m_hotzoneCenters;
};
