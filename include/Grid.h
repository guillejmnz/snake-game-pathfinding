#pragma once

#include <array>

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

class Grid {
public:
    static constexpr int Columns = 32;
    static constexpr int Rows = 30;
    static constexpr int CellCount = Columns * Rows;

    Grid();

    static bool Contains(Cell cell);
    static int Index(Cell cell);
    static Cell FromIndex(int index);
    bool IsObstacle(Cell cell) const;

private:
    std::array<bool, CellCount> m_obstacles{};
};
