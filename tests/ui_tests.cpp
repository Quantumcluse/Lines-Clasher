#include "ui/Assets.hpp"
#include "ui/Game.hpp"

#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RenderTexture.hpp>

#include <doctest/doctest.h>

using namespace clasher;

namespace
{
using Key = sf::Keyboard::Key;

void press(Game& game, Key key)
{
    game.handle(sf::Event::KeyPressed{key, sf::Keyboard::Scan::Unknown, false, false, false, false});
}

void run(Game& game, float seconds)
{
    for (float t = 0.F; t < seconds; t += 0.01F)
        game.update(0.01F);
}
} // namespace

TEST_SUITE_BEGIN("ui");

TEST_CASE("missing assets are reported by name")
{
    CHECK_THROWS_WITH_AS(Assets("no-such-folder"), doctest::Contains("Pixelade.ttf"), AssetError);
}

TEST_CASE("a player can go from the menu through a round and back")
{
    Assets assets(CLASHER_ASSETS);
    Game   game(assets);
    CHECK(game.screen() == Screen::Menu);

    press(game, Key::Down);
    press(game, Key::Enter);
    CHECK_FALSE(game.againstBot());
    CHECK(game.screen() == Screen::Countdown);
    run(game, Game::kCountdown + 0.02F);
    REQUIRE(game.screen() == Screen::Playing);

    press(game, Key::Escape);
    CHECK(game.screen() == Screen::Paused);
    const int moves = game.round().moves();
    run(game, 1.F);
    CHECK(game.round().moves() == moves);
    press(game, Key::P);
    run(game, Game::kCountdown + 0.02F);
    CHECK(game.screen() == Screen::Playing);

    // Nobody steers, so both meet in the middle.
    run(game, 5.F);
    REQUIRE(game.screen() == Screen::RoundOver);
    CHECK(game.match().history().size() == 1);
    press(game, Key::Enter);
    CHECK(game.screen() == Screen::Countdown);
    press(game, Key::P);
    press(game, Key::Escape);
    CHECK(game.screen() == Screen::Menu);
}

TEST_CASE("buttons react to the mouse")
{
    Assets assets(CLASHER_ASSETS);
    Game   game(assets);
    game.clickAt({5.F, 5.F});
    CHECK(game.screen() == Screen::Menu);
    game.clickAt({Game::kWidth / 2.F, 270.F});
    CHECK(game.screen() == Screen::Countdown);
    CHECK(game.againstBot());
}

TEST_CASE("the computer steers its rider and the game draws")
{
    Assets assets(CLASHER_ASSETS);
    Game   game(assets);
    press(game, Key::Enter);
    run(game, Game::kCountdown + 0.6F);
    CHECK(game.round().moves() > 5);

    sf::RenderTexture texture(sf::Vector2u(static_cast<unsigned>(Game::kWidth), static_cast<unsigned>(Game::kHeight)));
    game.draw(texture);
    texture.display();
    const sf::Image image = texture.getTexture().copyToImage();
    const Cell      start{Game::kColumns / 4, Game::kRows / 2};
    const auto      x = static_cast<unsigned>((static_cast<float>(start.x) + 0.5F) * Game::kCell);
    const auto      y = static_cast<unsigned>(Game::kBar + (static_cast<float>(start.y) + 0.5F) * Game::kCell);
    const sf::Color trail = image.getPixel({x, y});
    CHECK(trail.r > 180);
    CHECK(trail.g < 120);
}

TEST_CASE("the view keeps the shape of the arena")
{
    const sf::FloatRect wide = fittedView({2000, 644}).getViewport();
    CHECK(wide.size.y == doctest::Approx(1.F));
    CHECK(wide.size.x == doctest::Approx(0.4F));
    CHECK(wide.position.x == doctest::Approx(0.3F));
    CHECK(fittedView({800, 2000}).getViewport().size.x == doctest::Approx(1.F));
}

TEST_SUITE_END();
