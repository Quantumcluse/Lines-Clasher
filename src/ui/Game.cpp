#include "ui/Game.hpp"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <algorithm>
#include <cmath>

namespace clasher
{
namespace
{
using Key = sf::Keyboard::Key;

const sf::Color kRedColour(255, 84, 84);
const sf::Color kGreenColour(96, 232, 120);
const sf::Color kTitle(140, 186, 222);
const sf::Color kQuiet(150, 165, 185);
constexpr float kMiddle = Game::kWidth / 2.F;

const sf::Vector2f kButtonSize{200.F, 100.F};
const sf::Vector2f kButtonArea{200.F, 68.F}; // The image has a transparent margin.

sf::Color colourOf(Mark mark)
{
    return mark == Mark::Red ? kRedColour : kGreenColour;
}
} // namespace

sf::View fittedView(sf::Vector2u windowSize)
{
    const float   window = static_cast<float>(std::max(windowSize.x, 1U)) / static_cast<float>(std::max(windowSize.y, 1U));
    const float   wanted = Game::kWidth / Game::kHeight;
    sf::FloatRect port({0.F, 0.F}, {1.F, 1.F});
    if (window > wanted)
    {
        port.size.x     = wanted / window;
        port.position.x = (1.F - port.size.x) / 2.F;
    }
    else
    {
        port.size.y     = window / wanted;
        port.position.y = (1.F - port.size.y) / 2.F;
    }
    sf::View view({Game::kWidth / 2.F, Game::kHeight / 2.F}, {Game::kWidth, Game::kHeight});
    view.setViewport(port);
    return view;
}

Game::Game(Assets& assets) : m_assets(assets), m_click(assets.click), m_gameOver(assets.gameOver)
{
    showMenu();
}

// Moving between screens ------------------------------------------------------

void Game::showMenu()
{
    m_screen = Screen::Menu;
    m_assets.gameMusic.stop();
    m_assets.menuMusic.play();
    m_selected = 0;
    m_buttons  = {{"1 Player", {kMiddle, 270.F}, [this] { startMatch(true); }},
                  {"2 Players", {kMiddle, 360.F}, [this] { startMatch(false); }},
                  {"Quit", {kMiddle, 450.F}, [this] { m_running = false; }}};
}

void Game::startMatch(bool againstBot)
{
    m_againstBot = againstBot;
    m_match      = {};
    m_assets.menuMusic.stop();
    m_assets.gameMusic.play();
    startRound();
}

void Game::startRound()
{
    m_round  = Round(kColumns, kRows);
    m_screen = Screen::Countdown;
    m_wait   = kCountdown;
    m_buttons.clear();
    if (m_assets.gameMusic.getStatus() != sf::SoundSource::Status::Playing)
        m_assets.gameMusic.play();
}

void Game::finishRound()
{
    m_match.record(m_round.outcome());
    m_screen = Screen::RoundOver;
    m_assets.gameMusic.pause();
    m_gameOver.play();
    m_selected = 0;
    if (m_match.over())
        m_buttons = {{"Restart", {kMiddle, 370.F}, [this] { startMatch(m_againstBot); }},
                     {"Menu", {kMiddle, 460.F}, [this] { showMenu(); }}};
    else
        m_buttons = {{"Next round", {kMiddle, 370.F}, [this] { startRound(); }},
                     {"Menu", {kMiddle, 460.F}, [this] { showMenu(); }}};
}

void Game::pause()
{
    m_screen = Screen::Paused;
    m_assets.gameMusic.pause();
    m_selected = 0;
    m_buttons  = {{"Continue", {kMiddle, 320.F}, [this] { resume(); }},
                  {"Menu", {kMiddle, 410.F}, [this] { showMenu(); }}};
}

void Game::resume()
{
    // Count down again, so the player is not thrown straight back into the action.
    m_screen = Screen::Countdown;
    m_wait   = kCountdown;
    m_buttons.clear();
    m_assets.gameMusic.play();
}

void Game::toggleMute()
{
    m_muted = !m_muted;
    m_assets.menuMusic.setVolume(m_muted ? 0.F : 50.F);
    m_assets.gameMusic.setVolume(m_muted ? 0.F : 40.F);
    m_click.setVolume(m_muted ? 0.F : 100.F);
    m_gameOver.setVolume(m_muted ? 0.F : 100.F);
}

// Input -------------------------------------------------------------------------

void Game::handle(const sf::Event& event)
{
    if (event.is<sf::Event::Closed>())
        m_running = false;
    else if (event.is<sf::Event::FocusLost>() && (m_screen == Screen::Playing || m_screen == Screen::Countdown))
        pause();
    else if (const auto* key = event.getIf<sf::Event::KeyPressed>())
        handleKey(key->code);
}

void Game::handleKey(Key key)
{
    if (key == Key::M)
    {
        toggleMute();
        return;
    }

    if (m_screen == Screen::Playing || m_screen == Screen::Countdown)
    {
        switch (key)
        {
            case Key::Up:
                m_round.turn(Round::kRed, Direction::Up);
                return;
            case Key::Right:
                m_round.turn(Round::kRed, Direction::Right);
                return;
            case Key::Down:
                m_round.turn(Round::kRed, Direction::Down);
                return;
            case Key::Left:
                m_round.turn(Round::kRed, Direction::Left);
                return;
            case Key::P:
            case Key::Escape:
                pause();
                return;
            default:
                break;
        }
        // With one player, WASD steers the same rider as the arrow keys.
        const int rider = m_againstBot ? Round::kRed : Round::kGreen;
        if (key == Key::W)
            m_round.turn(rider, Direction::Up);
        else if (key == Key::D)
            m_round.turn(rider, Direction::Right);
        else if (key == Key::S)
            m_round.turn(rider, Direction::Down);
        else if (key == Key::A)
            m_round.turn(rider, Direction::Left);
        return;
    }

    if (key == Key::Up || key == Key::W)
        m_selected = (m_selected + m_buttons.size() - 1) % m_buttons.size();
    else if (key == Key::Down || key == Key::S)
        m_selected = (m_selected + 1) % m_buttons.size();
    else if (key == Key::Enter || key == Key::Space)
        press(m_selected);
    else if (key == Key::Escape && m_screen != Screen::Menu)
        showMenu();
    else if (key == Key::P && m_screen == Screen::Paused)
        resume();
}

void Game::pointAt(sf::Vector2f point)
{
    if (const auto button = buttonAt(point))
        m_selected = *button;
}

void Game::clickAt(sf::Vector2f point)
{
    if (const auto button = buttonAt(point))
        press(*button);
}

void Game::press(std::size_t button)
{
    m_click.play();
    // Copy the action first: running it usually replaces the buttons.
    const std::function<void()> action = m_buttons.at(button).action;
    action();
}

std::optional<std::size_t> Game::buttonAt(sf::Vector2f point) const
{
    for (std::size_t i = 0; i < m_buttons.size(); ++i)
        if (sf::FloatRect(m_buttons[i].centre - kButtonArea / 2.F, kButtonArea).contains(point))
            return i;
    return std::nullopt;
}

// Time --------------------------------------------------------------------------

void Game::update(float seconds)
{
    if (m_screen == Screen::Countdown)
    {
        m_wait -= seconds;
        if (m_wait <= 0.F)
        {
            m_screen = Screen::Playing;
            m_wait   = kMoveTime;
        }
        return;
    }
    if (m_screen != Screen::Playing)
        return;

    m_wait -= seconds;
    while (m_wait <= 0.F && m_screen == Screen::Playing)
    {
        m_wait += kMoveTime;
        if (m_againstBot)
            m_round.turn(Round::kGreen, m_bot.choose(m_round, Round::kGreen));
        if (m_round.advance() != Outcome::Running)
            finishRound();
    }
}

// Drawing -------------------------------------------------------------------------

void Game::draw(sf::RenderTarget& target) const
{
    sf::Sprite         background(m_assets.background);
    const sf::Vector2f size(m_assets.background.getSize());
    background.setScale({kWidth / size.x, kHeight / size.y});
    target.draw(background);

    if (m_screen == Screen::Menu)
    {
        drawText(target, "Lines Clasher", {kMiddle, 110.F}, 96, kTitle);
        drawText(target, "Choose Game Mode", {kMiddle, 190.F}, 40, sf::Color::White);
        drawButtons(target);
        drawText(target, "Red: arrow keys     Green: W A S D", {kMiddle, 545.F}, 28, kQuiet);
        drawText(target, "Esc: pause     M: mute", {kMiddle, 580.F}, 28, kQuiet);
        return;
    }

    drawArena(target);
    drawBar(target);
    if (m_screen == Screen::Countdown)
    {
        const int count = static_cast<int>(std::ceil(m_wait / kCountdown * 3.F));
        drawText(target, std::to_string(std::max(count, 1)), {kMiddle, 200.F}, 120, sf::Color::White);
    }
    else if (m_screen == Screen::Paused)
    {
        dim(target);
        drawText(target, "Paused", {kMiddle, 200.F}, 90, kTitle);
        drawButtons(target);
    }
    else if (m_screen == Screen::RoundOver)
    {
        dim(target);
        const Outcome     outcome = m_round.outcome();
        const std::string winner  = outcome == Outcome::RedWins ? "Red Player" : "Green Player";
        const sf::Color   colour  = outcome == Outcome::RedWins ? kRedColour : kGreenColour;
        if (outcome == Outcome::Draw)
            drawText(target, "Draw!", {kMiddle, 180.F}, 90, sf::Color::White);
        else
            drawText(target, winner + (m_match.over() ? " Wins the Match!" : " Wins!"), {kMiddle, 180.F}, 72, colour);
        drawText(target,
                 std::to_string(m_match.wins(Outcome::RedWins)) + " - " + std::to_string(m_match.wins(Outcome::GreenWins)),
                 {kMiddle, 265.F},
                 60,
                 sf::Color::White);
        drawButtons(target);
    }
}

void Game::drawArena(sf::RenderTarget& target) const
{
    const Grid&     grid = m_round.grid();
    sf::VertexArray squares(sf::PrimitiveType::Triangles);
    const auto      square = [&](Cell cell, sf::Color colour, float grow) {
        const sf::Vector2f a(static_cast<float>(cell.x) * kCell - grow, kBar + static_cast<float>(cell.y) * kCell - grow);
        const sf::Vector2f b = a + sf::Vector2f(kCell + 2.F * grow, kCell + 2.F * grow);
        for (const sf::Vector2f point : {a, sf::Vector2f(b.x, a.y), b, a, b, sf::Vector2f(a.x, b.y)})
            squares.append(sf::Vertex{point, colour, {}});
    };
    const auto withAlpha = [](sf::Color colour, std::uint8_t alpha) {
        colour.a = alpha;
        return colour;
    };

    for (const float grow : {4.F, 0.F})
        for (int y = 0; y < grid.height(); ++y)
            for (int x = 0; x < grid.width(); ++x)
                if (const Mark mark = grid.at({x, y}); mark != Mark::Empty)
                    square({x, y}, withAlpha(colourOf(mark), grow > 0.F ? 36 : 220), grow);
    for (const int index : {Round::kRed, Round::kGreen})
    {
        const Rider& rider = m_round.rider(index);
        if (grid.contains(rider.head))
            square(rider.head, rider.crashed ? sf::Color(255, 190, 60) : sf::Color::White, rider.crashed ? 5.F : 1.F);
    }
    target.draw(squares);
}

void Game::drawBar(sf::RenderTarget& target) const
{
    sf::RectangleShape bar({kWidth, kBar});
    bar.setFillColor(sf::Color(8, 14, 22));
    target.draw(bar);
    sf::RectangleShape edge({kWidth, 2.F});
    edge.setPosition({0.F, kBar - 2.F});
    edge.setFillColor(sf::Color(70, 110, 140));
    target.draw(edge);

    drawText(target, "Red  " + std::to_string(m_match.wins(Outcome::RedWins)), {70.F, 20.F}, 32, kRedColour);
    drawText(target,
             std::string(m_againstBot ? "Computer  " : "Green  ") + std::to_string(m_match.wins(Outcome::GreenWins)),
             {kWidth - 90.F, 20.F},
             32,
             kGreenColour);
    drawText(target, "First to " + std::to_string(Match::kRoundsToWin), {kMiddle, 20.F}, 28, kQuiet);
}

void Game::drawButtons(sf::RenderTarget& target) const
{
    for (std::size_t i = 0; i < m_buttons.size(); ++i)
    {
        const bool selected = i == m_selected;
        sf::Sprite image(selected ? m_assets.buttonHover : m_assets.button);
        image.setPosition(m_buttons[i].centre - kButtonSize / 2.F);
        target.draw(image);
        drawText(target, m_buttons[i].label, m_buttons[i].centre, 36, selected ? sf::Color(40, 60, 80) : sf::Color::White);
    }
}

void Game::drawText(sf::RenderTarget&  target,
                    const std::string& text,
                    sf::Vector2f       centre,
                    unsigned           size,
                    sf::Color          colour) const
{
    sf::Text            drawable(m_assets.font, text, size);
    const sf::FloatRect bounds = drawable.getLocalBounds();
    const sf::Vector2f  corner = centre - bounds.position - bounds.size / 2.F;
    drawable.setPosition({std::round(corner.x), std::round(corner.y)});
    drawable.setFillColor(colour);
    target.draw(drawable);
}

void Game::dim(sf::RenderTarget& target) const
{
    sf::RectangleShape shade({kWidth, kHeight});
    shade.setFillColor(sf::Color(0, 4, 10, 190));
    target.draw(shade);
}
} // namespace clasher
