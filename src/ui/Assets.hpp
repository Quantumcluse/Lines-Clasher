#pragma once

#include <SFML/Audio/Music.hpp>
#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <filesystem>
#include <stdexcept>

namespace clasher
{
struct AssetError : std::runtime_error
{
    using std::runtime_error::runtime_error;
};

/// Every file the game needs, loaded once. Throws AssetError if one is missing.
struct Assets
{
    explicit Assets(const std::filesystem::path& folder);

    /// Looks for the assets folder next to the program, then in the current folder.
    [[nodiscard]] static std::filesystem::path find(const std::filesystem::path& program);

    sf::Font        font;
    sf::Texture     background;
    sf::Texture     button;
    sf::Texture     buttonHover;
    sf::SoundBuffer click;
    sf::SoundBuffer gameOver;
    sf::Music       menuMusic;
    sf::Music       gameMusic;
};
} // namespace clasher
