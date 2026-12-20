#include "game/Bot.hpp"
#include "game/Match.hpp"
#include "game/Round.hpp"

#include <doctest/doctest.h>

#include <stdexcept>
#include <utility>

using namespace clasher;

TEST_SUITE_BEGIN("rules");

TEST_CASE("the grid knows its borders and its trails")
{
    CHECK_THROWS_AS(Grid(3, 10), std::invalid_argument);
    Grid grid(8, 6);
    CHECK(grid.free({0, 0}));
    CHECK(grid.free({7, 5}));
    CHECK_FALSE(grid.free({8, 0}));
    CHECK_FALSE(grid.free({0, -1}));
    grid.set({3, 2}, Mark::Red);
    CHECK_FALSE(grid.free({3, 2}));
    CHECK(grid.at({3, 2}) == Mark::Red);
    CHECK(grid.at({2, 3}) == Mark::Empty);
}

TEST_CASE("the turn queue keeps order and refuses useless turns")
{
    TurnQueue queue;
    CHECK_FALSE(queue.push(Direction::Right, Direction::Right));
    CHECK_FALSE(queue.push(Direction::Left, Direction::Right));
    CHECK(queue.push(Direction::Up, Direction::Right));
    CHECK_FALSE(queue.push(Direction::Down, Direction::Right)); // It would reverse the queued turn.
    CHECK(queue.push(Direction::Left, Direction::Right));
    CHECK(queue.push(Direction::Down, Direction::Right));
    CHECK_FALSE(queue.push(Direction::Right, Direction::Right)); // Full.

    CHECK(queue.pop() == Direction::Up);
    CHECK(queue.push(Direction::Right, Direction::Up)); // Wraps around in the buffer.
    CHECK(queue.pop() == Direction::Left);
    CHECK(queue.pop() == Direction::Down);
    CHECK(queue.pop() == Direction::Right);
    CHECK_FALSE(queue.pop().has_value());
}

TEST_CASE("two quick turns make a U-turn over two moves")
{
    Round      round(40, 30);
    const Cell start = round.rider(Round::kRed).head;
    round.turn(Round::kRed, Direction::Up);
    round.turn(Round::kRed, Direction::Left);
    round.advance();
    CHECK(round.rider(Round::kRed).head == Cell{start.x, start.y - 1});
    round.advance();
    CHECK(round.rider(Round::kRed).head == Cell{start.x - 1, start.y - 1});
    CHECK(round.outcome() == Outcome::Running);
}

TEST_CASE("riders that meet head-on draw")
{
    // An even and an odd gap: they enter the same square, or each other's trail.
    for (const int width : {40, 41})
    {
        Round round(width, 20);
        while (round.advance() == Outcome::Running)
        {
        }
        CAPTURE(width);
        CHECK(round.outcome() == Outcome::Draw);
    }
}

TEST_CASE("hitting the wall loses the round")
{
    Round round(40, 20);
    round.turn(Round::kRed, Direction::Up);
    round.turn(Round::kGreen, Direction::Up);
    round.turn(Round::kGreen, Direction::Right);
    while (round.advance() == Outcome::Running)
    {
    }
    CHECK(round.outcome() != Outcome::Running);
    const int moves = round.moves();
    round.advance(); // Nothing moves after the end.
    CHECK(round.moves() == moves);
}

TEST_CASE("hitting a trail loses the round")
{
    Round round(60, 40);
    // Red circles into its own trail; green drives away safely.
    round.turn(Round::kGreen, Direction::Up);
    for (int i = 0; i < 3; ++i)
        round.advance();
    for (const Direction direction : {Direction::Down, Direction::Left, Direction::Up})
    {
        round.turn(Round::kRed, direction);
        round.advance();
    }
    CHECK(round.outcome() == Outcome::GreenWins);
    CHECK(round.rider(Round::kRed).crashed);
    CHECK_FALSE(round.rider(Round::kGreen).crashed);
}

TEST_CASE("a match ends after three wins and ignores draws")
{
    Match match;
    match.record(Outcome::Running);
    match.record(Outcome::RedWins);
    match.record(Outcome::Draw);
    match.record(Outcome::RedWins);
    match.record(Outcome::GreenWins);
    CHECK_FALSE(match.over());
    match.record(Outcome::RedWins);
    CHECK(match.over());
    match.record(Outcome::GreenWins); // Too late.
    CHECK(match.wins(Outcome::GreenWins) == 1);
    CHECK(match.history().size() == 5);
}

TEST_SUITE_END();

TEST_SUITE_BEGIN("bot");

TEST_CASE("territory is split by distance")
{
    // A wall down the middle leaves two separate halves.
    Grid grid(9, 5);
    for (int y = 0; y < 5; ++y)
        grid.set({4, y}, Mark::Red);
    grid.set({0, 2}, Mark::Red);
    grid.set({6, 2}, Mark::Green);
    const Territory split = divide(grid, {0, 2}, {6, 2});
    CHECK(split.mine == 19);
    CHECK(split.theirs == 19);
    CHECK_FALSE(split.connected);

    grid.set({4, 0}, Mark::Empty);
    const Territory open = divide(grid, {0, 2}, {6, 2});
    CHECK(open.connected);
    CHECK(open.mine + open.theirs == 39);
    CHECK(open.theirs > open.mine);
}

TEST_CASE("the bot never drives into a wall while another move exists")
{
    for (const int depth : {1, 2, 3})
    {
        Round     round(24, 18);
        const Bot bot(depth);
        while (round.outcome() == Outcome::Running)
        {
            for (const int rider : {Round::kRed, Round::kGreen})
            {
                const Rider& me      = round.rider(rider);
                bool         hasMove = false;
                for (const Direction direction : kDirections)
                    hasMove = hasMove || round.grid().free(me.head.next(direction));
                const Direction choice = bot.choose(round, rider);
                if (hasMove)
                    CHECK(round.grid().free(me.head.next(choice)));
                round.turn(rider, choice);
            }
            round.advance();
        }
        CHECK(round.moves() > 20);
    }
}

TEST_CASE("the bot beats a player who only avoids crashes")
{
    int wins = 0;
    for (int game = 0; game < 6; ++game)
    {
        Round     round(40 + game, 30 + game);
        const Bot bot;
        while (round.outcome() == Outcome::Running)
        {
            const Rider& red = round.rider(Round::kRed);
            for (const int side : {0, 1, 3})
            {
                const auto direction = static_cast<Direction>((static_cast<int>(red.direction) + side) % 4);
                if (round.grid().free(red.head.next(direction)))
                {
                    round.turn(Round::kRed, direction);
                    break;
                }
            }
            round.turn(Round::kGreen, bot.choose(round, Round::kGreen));
            round.advance();
        }
        wins += round.outcome() == Outcome::GreenWins ? 1 : 0;
    }
    CHECK(wins >= 5);
}

TEST_SUITE_END();
