#pragma once

#include "Grid.h"

#include <deque>

class Snake {
public:
    Snake();

    // Places a three-segment snake on the left of the board, heading right.
    void Reset(const Grid& grid = Grid());
    // Places an arbitrary body (head first), used by the demo scenarios.
    void Place(const std::deque<Cell>& body, Cell heading);
    // Player input: accepts one turn per movement step and never a reversal.
    void QueueDirection(Cell direction);
    // AI input: replaces this step's turn, still never a reversal.
    void Steer(Cell direction);

    Cell Head() const;
    Cell NextHead() const;
    Cell Heading() const;
    const std::deque<Cell>& Body() const;
    bool HitsBody(Cell nextHead, bool growing) const;
    void Move(bool growing);

private:
    std::deque<Cell> m_body;
    Cell m_direction = Direction::Right;
    Cell m_pendingDirection = Direction::Right;
};
