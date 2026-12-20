// Renders the README screenshots without opening a window.
// Usage: lines_clasher_capture <assets folder> <output folder>

#include "game/Bot.hpp"
#include "ui/Assets.hpp"
#include "ui/Game.hpp"

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RenderTexture.hpp>

#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace
{
using Key = sf::Keyboard::Key;

void press(clasher::Game& game, Key key)
{
    game.handle(sf::Event::KeyPressed{key, sf::Keyboard::Scan::Unknown, false, false, false, false});
}

void capture(const clasher::Game& game, const std::filesystem::path& file)
{
    sf::RenderTexture texture(sf::Vector2u(static_cast<unsigned>(clasher::Game::kWidth),
                                           static_cast<unsigned>(clasher::Game::kHeight)));
    texture.clear();
    game.draw(texture);
    texture.display();
    if (!texture.getTexture().copyToImage().saveToFile(file))
        throw std::runtime_error("cannot write " + file.string());
    std::cout << file.string() << '\n';
}

/// A second computer player takes the arrow keys, so the round is a real one.
void steerRed(clasher::Game& game)
{
    switch (clasher::Bot(2).choose(game.round(), clasher::Round::kRed))
    {
        case clasher::Direction::Up:
            return press(game, Key::Up);
        case clasher::Direction::Right:
            return press(game, Key::Right);
        case clasher::Direction::Down:
            return press(game, Key::Down);
        default:
            return press(game, Key::Left);
    }
}
} // namespace

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        std::cerr << "Usage: lines_clasher_capture <assets folder> <output folder>\n";
        return 2;
    }
    try
    {
        const std::filesystem::path folder = argv[2];
        std::filesystem::create_directories(folder);
        clasher::Assets assets(argv[1]);
        clasher::Game   game(assets);
        capture(game, folder / "menu.png");

        press(game, Key::Enter);
        game.update(clasher::Game::kCountdown);
        bool playCaptured = false;
        while (game.screen() == clasher::Screen::Playing)
        {
            steerRed(game);
            game.update(clasher::Game::kMoveTime);
            if (!playCaptured && game.round().moves() >= 520)
            {
                capture(game, folder / "play.png");
                playCaptured = true;
            }
        }
        capture(game, folder / "round-over.png");
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Capture failed: " << error.what() << '\n';
        return 1;
    }
}
