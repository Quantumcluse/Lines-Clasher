#include "ui/Assets.hpp"
#include "ui/Game.hpp"

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>

#include <algorithm>
#include <exception>
#include <iostream>

int main(int argc, char** argv)
{
    try
    {
        clasher::Assets assets(clasher::Assets::find(argc > 0 ? argv[0] : ""));
        clasher::Game   game(assets);

        const sf::Vector2u size(static_cast<unsigned>(clasher::Game::kWidth), static_cast<unsigned>(clasher::Game::kHeight));
        sf::RenderWindow   window(sf::VideoMode(size), "Lines Clasher");
        window.setVerticalSyncEnabled(true);
        window.setKeyRepeatEnabled(false);
        window.setView(clasher::fittedView(window.getSize()));

        sf::Clock clock;
        while (game.running())
        {
            while (const std::optional event = window.pollEvent())
            {
                if (event->is<sf::Event::Resized>())
                    window.setView(clasher::fittedView(window.getSize()));
                else if (const auto* moved = event->getIf<sf::Event::MouseMoved>())
                    game.pointAt(window.mapPixelToCoords(moved->position));
                else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>())
                {
                    if (pressed->button == sf::Mouse::Button::Left)
                        game.clickAt(window.mapPixelToCoords(pressed->position));
                }
                else
                    game.handle(*event);
            }
            // A long stall must not turn into a burst of moves.
            game.update(std::min(clock.restart().asSeconds(), 0.1F));
            window.clear();
            game.draw(window);
            window.display();
        }
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Lines Clasher stopped: " << error.what() << '\n';
        return 1;
    }
}
