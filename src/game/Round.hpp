#pragma once

#include "game/Grid.hpp"
#include "game/TurnQueue.hpp"

#include <array>

namespace clasher
{
enum class Outcome
{
    Running,
    RedWins,
    GreenWins,
    Draw
};

struct Rider
{
    Cell      head;
    Direction direction = Direction::Right;
    Mark      mark      = Mark::Red;
    TurnQueue turns;
    bool      crashed = false;
};

/// One round: two riders leave trails until one of them hits something.
class Round
{
public:
    static constexpr int kRed   = 0;
    static constexpr int kGreen = 1;

    Round(int width, int height);

    /// Queues a turn for a rider. Returns whether it was accepted.
    bool turn(int rider, Direction direction);

    /// Moves both riders one square at the same time.
    Outcome advance();

    [[nodiscard]] const Grid&  grid() const { return m_grid; }
    [[nodiscard]] const Rider& rider(int index) const { return m_riders.at(static_cast<std::size_t>(index)); }
    [[nodiscard]] Outcome      outcome() const { return m_outcome; }
    [[nodiscard]] int          moves() const { return m_moves; }

private:
    Grid                 m_grid;
    std::array<Rider, 2> m_riders;
    Outcome              m_outcome = Outcome::Running;
    int                  m_moves   = 0;
};
} // namespace clasher
