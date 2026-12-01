#pragma once

#include "Grid.h"

#include <deque>
#include <vector>

class Pathfinder {
public:
    // Segments are ordered head first. A nonempty path includes both endpoints.
    static std::vector<Cell> FindPath(const Grid& grid, const std::deque<Cell>& segments,
                                      Cell heading, Cell destination);
};
