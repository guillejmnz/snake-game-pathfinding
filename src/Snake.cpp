#include "Snake.h"

#include <algorithm>
#include <iterator>

Snake::Snake()
{
    Reset();
}

void Snake::Reset(const Grid& grid)
{
    // On the 32 x 30 reference board this is the original start: (5, 15).
    const Cell head{std::max(2, grid.Columns() / 6), grid.Rows() / 2};
    Place({head, head + Direction::Left, head + Direction::Left + Direction::Left}, Direction::Right);
}

void Snake::Place(const std::deque<Cell>& body, Cell heading)
{
    m_body = body;
    m_direction = heading;
    m_pendingDirection = heading;
}

void Snake::QueueDirection(Cell direction)
{
    if (m_pendingDirection == m_direction && direction != -m_direction) {
        m_pendingDirection = direction;
    }
}

void Snake::Steer(Cell direction)
{
    if (direction != -m_direction) {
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
