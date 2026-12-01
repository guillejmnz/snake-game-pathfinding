#include "Snake.h"

#include <algorithm>
#include <iterator>

Snake::Snake()
{
    Reset();
}

void Snake::Reset()
{
    m_body = {{5, 15}, {4, 15}, {3, 15}};
    m_direction = Direction::Right;
    m_pendingDirection = m_direction;
}

void Snake::QueueDirection(Cell direction)
{
    if (m_pendingDirection == m_direction && direction != -m_direction) {
        m_pendingDirection = direction;
    }
}

Cell Snake::Head() const
{
    return m_body.front();
}

Cell Snake::NextHead() const
{
    return Head() + m_pendingDirection;
}

Cell Snake::Heading() const
{
    return m_direction;
}

const std::deque<Cell>& Snake::Body() const
{
    return m_body;
}

bool Snake::HitsBody(Cell nextHead, bool growing) const
{
    // The current tail leaves its cell on a non-growing move.
    const auto occupiedEnd = growing ? m_body.end() : std::prev(m_body.end());
    return std::find(m_body.begin(), occupiedEnd, nextHead) != occupiedEnd;
}

void Snake::Move(bool growing)
{
    m_body.push_front(NextHead());
    if (!growing) {
        m_body.pop_back();
    }
    m_direction = m_pendingDirection;
}
