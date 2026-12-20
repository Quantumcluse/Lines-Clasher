#include "game/Bot.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>

namespace clasher
{
namespace
{
constexpr int kWin      = 100'000;
constexpr int kInfinity = std::numeric_limits<int>::max();

/// Copy of the arena made for searching. It has a blocked border, so a step
/// is one addition and one lookup with no bounds check. Squares already seen
/// carry the number of the current search, so nothing is cleared in between.
class Field
{
public:
    explicit Field(const Grid& grid) :
    m_stride(grid.width() + 2),
    m_steps{-m_stride, 1, m_stride, -1},
    m_blocked(static_cast<std::size_t>(m_stride) * static_cast<std::size_t>(grid.height() + 2), 1),
    m_seen(m_blocked.size(), 0)
    {
        for (int y = 0; y < grid.height(); ++y)
            for (int x = 0; x < grid.width(); ++x)
                m_blocked[static_cast<std::size_t>(at({x, y}))] = grid.free({x, y}) ? 0 : 1;
        m_queue.reserve(m_blocked.size() + 2);
    }

    [[nodiscard]] int at(Cell cell) const { return (cell.y + 1) * m_stride + cell.x + 1; }
    [[nodiscard]] int step(int from, int direction) const { return from + m_steps[static_cast<std::size_t>(direction)]; }
    [[nodiscard]] bool free(int square) const { return m_blocked[static_cast<std::size_t>(square)] == 0; }
    void block(int square, bool blocked) { m_blocked[static_cast<std::size_t>(square)] = blocked ? 1 : 0; }

    Territory divide(int mine, int theirs)
    {
        // Each search uses two new numbers: one for my squares, one for theirs.
        m_number += 2;
        const std::uint32_t myNumber    = m_number;
        const std::uint32_t theirNumber = m_number + 1;

        Territory result;
        m_queue.clear();
        m_queue.push_back({mine, myNumber});
        m_queue.push_back({theirs, theirNumber});
        for (std::size_t front = 0; front < m_queue.size(); ++front)
        {
            const Entry current = m_queue[front];
            for (const int offset : m_steps)
            {
                const int  square = current.square + offset;
                const auto index  = static_cast<std::size_t>(square);
                if (m_blocked[index] != 0)
                    continue;
                std::uint32_t& seen = m_seen[index];
                if (seen >= myNumber)
                {
                    result.connected = result.connected || seen != current.owner;
                    continue;
                }
                seen = current.owner;
                ++(current.owner == myNumber ? result.mine : result.theirs);
                m_queue.push_back({square, current.owner});
            }
        }
        return result;
    }

private:
    struct Entry
    {
        int           square;
        std::uint32_t owner;
    };

    int                        m_stride;
    std::array<int, 4>         m_steps; // In the order of Direction.
    std::vector<std::uint8_t>  m_blocked;
    std::vector<std::uint32_t> m_seen;
    std::vector<Entry>         m_queue;
    std::uint32_t              m_number = 0;
};

class Search
{
public:
    explicit Search(const Grid& grid) : m_field(grid) {}

    [[nodiscard]] int at(Cell cell) const { return m_field.at(cell); }

    /// Value of my move `to`, answered by the opponent's best reply.
    int afterMyMove(int to, int theirs, int depth, int alpha, int beta)
    {
        m_field.block(to, true);
        int  best    = kInfinity;
        bool canMove = false;
        for (int direction = 0; direction < 4 && beta > alpha; ++direction)
        {
            const int reply = m_field.step(theirs, direction);
            // Moves happen together, so the opponent can also enter the square I just took: a draw.
            const bool headOn = reply == to;
            if (!headOn && !m_field.free(reply))
                continue;
            canMove   = true;
            int value = 0;
            if (!headOn)
            {
                m_field.block(reply, true);
                value = bestMove(to, reply, depth - 1, alpha, beta);
                m_field.block(reply, false);
            }
            best = std::min(best, value);
            beta = std::min(beta, best);
        }
        m_field.block(to, false);
        return canMove ? best : kWin + depth;
    }

private:
    int bestMove(int mine, int theirs, int depth, int alpha, int beta)
    {
        if (depth <= 0)
            return evaluate(mine, theirs);
        int best = -kWin - depth; // No free square left: I lose.
        for (int direction = 0; direction < 4 && beta > alpha; ++direction)
        {
            const int to = m_field.step(mine, direction);
            if (!m_field.free(to))
                continue;
            best  = std::max(best, afterMyMove(to, theirs, depth, alpha, beta));
            alpha = std::max(alpha, best);
        }
        return best;
    }

    int evaluate(int mine, int theirs)
    {
        const Territory territory = m_field.divide(mine, theirs);
        const int       lead      = territory.mine - territory.theirs;
        // Once the sides are cut off from each other, the larger area decides the round.
        return territory.connected ? lead : lead * 10;
    }

    Field m_field;
};
} // namespace

Territory divide(const Grid& grid, Cell mine, Cell theirs)
{
    Field field(grid);
    return field.divide(field.at(mine), field.at(theirs));
}

Direction Bot::choose(const Round& round, int rider) const
{
    const Rider& me     = round.rider(rider);
    const Cell   theirs = round.rider(1 - rider).head;
    Search       search(round.grid());

    // Trying straight on first keeps the bot from zigzagging between equal moves.
    Direction best      = me.direction;
    int       bestValue = -kInfinity;
    const int forward   = static_cast<int>(me.direction);
    for (const int side : {0, 1, 3})
    {
        const auto direction = static_cast<Direction>((forward + side) % 4);
        const Cell to        = me.head.next(direction);
        if (!round.grid().free(to))
            continue;
        const int value = search.afterMyMove(search.at(to), search.at(theirs), m_depth, bestValue, kInfinity);
        if (value > bestValue)
        {
            bestValue = value;
            best      = direction;
        }
    }
    return best;
}
} // namespace clasher
