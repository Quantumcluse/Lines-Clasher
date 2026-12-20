#pragma once

#include "game/Grid.hpp"

#include <array>
#include <cstddef>
#include <optional>

namespace clasher
{
/// Remembers the next turns of a player, oldest first, in a small ring buffer.
///
/// Without it, pressing two keys between two moves would lose the first one,
/// and a quick U-turn along your own trail would be impossible.
class TurnQueue
{
public:
    static constexpr std::size_t kCapacity = 3;

    /// Adds a turn. A turn that repeats or reverses the direction the player
    /// will have by then is ignored, and so is one that no longer fits.
    bool push(Direction turn, Direction current)
    {
        const Direction last = m_count > 0 ? m_turns[(m_first + m_count - 1) % kCapacity] : current;
        if (m_count == kCapacity || turn == last || turn == opposite(last))
            return false;
        m_turns[(m_first + m_count) % kCapacity] = turn;
        ++m_count;
        return true;
    }

    std::optional<Direction> pop()
    {
        if (m_count == 0)
            return std::nullopt;
        const Direction turn = m_turns[m_first];
        m_first              = (m_first + 1) % kCapacity;
        --m_count;
        return turn;
    }

    [[nodiscard]] std::size_t size() const { return m_count; }

private:
    std::array<Direction, kCapacity> m_turns{};
    std::size_t                      m_first = 0;
    std::size_t                      m_count = 0;
};
} // namespace clasher
