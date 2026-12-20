#include "game/Round.hpp"

namespace clasher
{
Round::Round(int width, int height) : m_grid(width, height)
{
    m_riders[kRed].head        = {width / 4, height / 2};
    m_riders[kRed].direction   = Direction::Right;
    m_riders[kRed].mark        = Mark::Red;
    m_riders[kGreen].head      = {width - 1 - width / 4, height / 2};
    m_riders[kGreen].direction = Direction::Left;
    m_riders[kGreen].mark      = Mark::Green;
    for (const Rider& rider : m_riders)
        m_grid.set(rider.head, rider.mark);
}

bool Round::turn(int rider, Direction direction)
{
    Rider& target = m_riders.at(static_cast<std::size_t>(rider));
    return target.turns.push(direction, target.direction);
}

Outcome Round::advance()
{
    if (m_outcome != Outcome::Running)
        return m_outcome;
    ++m_moves;

    // Both riders move before anyone crashes, so neither has an advantage.
    for (Rider& rider : m_riders)
    {
        rider.direction = rider.turns.pop().value_or(rider.direction);
        rider.head      = rider.head.next(rider.direction);
    }
    Rider& red    = m_riders[kRed];
    Rider& green  = m_riders[kGreen];
    red.crashed   = !m_grid.free(red.head) || red.head == green.head;
    green.crashed = !m_grid.free(green.head) || red.head == green.head;

    for (const Rider& rider : m_riders)
        if (!rider.crashed)
            m_grid.set(rider.head, rider.mark);

    if (red.crashed && green.crashed)
        m_outcome = Outcome::Draw;
    else if (red.crashed)
        m_outcome = Outcome::GreenWins;
    else if (green.crashed)
        m_outcome = Outcome::RedWins;
    return m_outcome;
}
} // namespace clasher
