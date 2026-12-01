#include "Grid.h"

Grid::Grid()
{
    for (int offset = 0; offset < 9; ++offset) {
        m_obstacles[Index({9, 4 + offset})] = true;
        m_obstacles[Index({17 + offset, 8})] = true;
        m_obstacles[Index({22, 17 + offset})] = true;
        m_obstacles[Index({6 + offset, 23})] = true;
    }
}

bool Grid::Contains(Cell cell)
{
    return cell.x >= 0 && cell.x < Columns && cell.y >= 0 && cell.y < Rows;
}

int Grid::Index(Cell cell)
{
    return cell.y * Columns + cell.x;
}

Cell Grid::FromIndex(int index)
{
    return {index % Columns, index / Columns};
}

bool Grid::IsObstacle(Cell cell) const
{
    return Contains(cell) && m_obstacles[Index(cell)];
}
