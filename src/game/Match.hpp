#pragma once

#include "game/Round.hpp"

#include <vector>

namespace clasher
{
/// Rounds played in a row until one side has won enough of them.
class Match
{
public:
    static constexpr int kRoundsToWin = 3;

    void record(Outcome outcome)
    {
        if (outcome != Outcome::Running && !over())
            m_history.push_back(outcome);
    }

    [[nodiscard]] int wins(Outcome side) const
    {
        int count = 0;
        for (const Outcome outcome : m_history)
            count += outcome == side ? 1 : 0;
        return count;
    }

    [[nodiscard]] bool over() const
    {
        return wins(Outcome::RedWins) == kRoundsToWin || wins(Outcome::GreenWins) == kRoundsToWin;
    }

    [[nodiscard]] const std::vector<Outcome>& history() const { return m_history; }

private:
    std::vector<Outcome> m_history;
};
} // namespace clasher
