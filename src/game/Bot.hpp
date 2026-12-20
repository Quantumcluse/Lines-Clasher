#pragma once

#include "game/Grid.hpp"
#include "game/Round.hpp"

#include <vector>

namespace clasher
{
/// How many free squares each side reaches before the other one.
struct Territory
{
    int  mine      = 0;
    int  theirs    = 0;
    bool connected = false; ///< Whether the two sides can still meet.
};

/// Splits the free squares between two heads with one breadth-first search
/// that starts from both at once. Each square is visited at most once: O(n).
[[nodiscard]] Territory divide(const Grid& grid, Cell mine, Cell theirs);

/// The computer player: alpha-beta search a few moves ahead, scoring the
/// positions at the end by territory.
class Bot
{
public:
    static constexpr int kDefaultDepth = 3;

    explicit Bot(int depth = kDefaultDepth) : m_depth(depth) {}

    /// Best direction for `rider`. It keeps going straight if it is trapped.
    [[nodiscard]] Direction choose(const Round& round, int rider) const;

private:
    int m_depth;
};
} // namespace clasher
