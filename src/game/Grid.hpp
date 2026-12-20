#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace clasher
{
enum class Direction : std::uint8_t
{
    Up,
    Right,
    Down,
    Left
};

inline constexpr std::array kDirections{Direction::Up, Direction::Right, Direction::Down, Direction::Left};

[[nodiscard]] constexpr Direction opposite(Direction direction)
{
    return static_cast<Direction>((static_cast<int>(direction) + 2) % 4);
}

struct Cell
{
    int x = 0;
    int y = 0;

    bool operator==(const Cell&) const = default;

    [[nodiscard]] constexpr Cell next(Direction direction) const
    {
        switch (direction)
        {
            case Direction::Up:
                return {x, y - 1};
            case Direction::Right:
                return {x + 1, y};
            case Direction::Down:
                return {x, y + 1};
            default:
                return {x - 1, y};
        }
    }
};

/// Who left a trail on a square. Empty squares can be entered.
enum class Mark : std::uint8_t
{
    Empty,
    Red,
    Green
};

/// The arena, stored row by row in one array. Looking up a square and leaving
/// a trail are both O(1), so a collision check never searches the trail.
class Grid
{
public:
    Grid(int width, int height);

    [[nodiscard]] int  width() const { return m_width; }
    [[nodiscard]] int  height() const { return m_height; }
    [[nodiscard]] bool contains(Cell cell) const
    {
        return cell.x >= 0 && cell.y >= 0 && cell.x < m_width && cell.y < m_height;
    }
    [[nodiscard]] Mark at(Cell cell) const { return m_marks[index(cell)]; }
    [[nodiscard]] bool free(Cell cell) const { return contains(cell) && at(cell) == Mark::Empty; }
    void               set(Cell cell, Mark mark) { m_marks[index(cell)] = mark; }

    [[nodiscard]] std::size_t size() const { return m_marks.size(); }
    [[nodiscard]] std::size_t index(Cell cell) const
    {
        return static_cast<std::size_t>(cell.y) * static_cast<std::size_t>(m_width) + static_cast<std::size_t>(cell.x);
    }

private:
    int               m_width;
    int               m_height;
    std::vector<Mark> m_marks;
};
} // namespace clasher
