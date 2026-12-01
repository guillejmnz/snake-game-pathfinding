#pragma once

#include "Grid.h"

#include <deque>

class Snake {
public:
    Snake();

    void Reset();
    void QueueDirection(Cell direction);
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
