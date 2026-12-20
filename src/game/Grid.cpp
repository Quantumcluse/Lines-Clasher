#include "game/Grid.hpp"

#include <stdexcept>

namespace clasher
{
Grid::Grid(int width, int height) : m_width(width), m_height(height)
{
    if (width < 4 || height < 4)
        throw std::invalid_argument("The arena must be at least 4 by 4 squares");
    m_marks.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), Mark::Empty);
}
} // namespace clasher
