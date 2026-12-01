#pragma once

#include "Grid.h"

#include <deque>
#include <optional>
#include <random>

class Fruit {
public:
    bool Spawn(const Grid& grid, const std::deque<Cell>& segments);
    std::optional<Cell> Position() const;

private:
    std::mt19937 m_random{std::random_device{}()};
    std::optional<Cell> m_position;
};
