#pragma once

#include "Grid.h"

#include <deque>
#include <optional>
#include <random>

// One collectible on the board. The game uses one instance for the regular fruit
// and another for the AI power-up.
class Fruit {
public:
    // Picks a uniformly random cell that is not a barrier, not the snake and not
    // `avoid`. Returns false and removes the fruit when no such cell exists.
    bool Spawn(const Grid& grid, const std::deque<Cell>& segments,
               std::optional<Cell> avoid = std::nullopt);
    void Place(Cell cell);
    void Clear();
    std::optional<Cell> Position() const;

private:
    std::mt19937 m_random{std::random_device{}()};
    std::optional<Cell> m_position;
};
