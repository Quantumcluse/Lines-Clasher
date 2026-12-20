#pragma once

#include "game/Bot.hpp"
#include "game/Match.hpp"
#include "game/Round.hpp"
#include "ui/Assets.hpp"

#include <SFML/Audio/Sound.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace clasher
{
enum class Screen
{
    Menu,
    Countdown,
    Playing,
    Paused,
    RoundOver
};

/// The screens around a match. It takes events and time, and draws on any
/// SFML target, so the tests can run it without a visible window.
class Game
{
public:
    static constexpr int   kColumns   = 80;
    static constexpr int   kRows      = 60;
    static constexpr float kCell      = 10.F;
    static constexpr float kBar       = 44.F;
    static constexpr float kWidth     = kColumns * kCell;
    static constexpr float kHeight    = kRows * kCell + kBar;
    static constexpr float kMoveTime  = 0.055F;
    static constexpr float kCountdown = 1.5F;

    explicit Game(Assets& assets);

    void handle(const sf::Event& event);

    /// The mouse at a point of the playing area: moved over it, or clicked on it.
    void pointAt(sf::Vector2f point);
    void clickAt(sf::Vector2f point);

    void update(float seconds);
    void draw(sf::RenderTarget& target) const;

    [[nodiscard]] Screen       screen() const { return m_screen; }
    [[nodiscard]] bool         running() const { return m_running; }
    [[nodiscard]] bool         againstBot() const { return m_againstBot; }
    [[nodiscard]] const Round& round() const { return m_round; }
    [[nodiscard]] const Match& match() const { return m_match; }

private:
    struct Button
    {
        std::string           label;
        sf::Vector2f          centre;
        std::function<void()> action;
    };

    void showMenu();
    void startMatch(bool againstBot);
    void startRound();
    void finishRound();
    void pause();
    void resume();
    void toggleMute();

    void handleKey(sf::Keyboard::Key key);
    void press(std::size_t button);
    [[nodiscard]] std::optional<std::size_t> buttonAt(sf::Vector2f point) const;

    void drawArena(sf::RenderTarget& target) const;
    void drawBar(sf::RenderTarget& target) const;
    void drawButtons(sf::RenderTarget& target) const;
    void drawText(sf::RenderTarget&  target,
                  const std::string& text,
                  sf::Vector2f       centre,
                  unsigned           size,
                  sf::Color          colour) const;
    void dim(sf::RenderTarget& target) const;

    Assets&             m_assets;
    sf::Sound           m_click;
    sf::Sound           m_gameOver;
    Bot                 m_bot;
    Round               m_round{kColumns, kRows};
    Match               m_match;
    Screen              m_screen     = Screen::Menu;
    std::vector<Button> m_buttons;
    std::size_t         m_selected   = 0;
    bool                m_againstBot = false;
    bool                m_running    = true;
    bool                m_muted      = false;
    float               m_wait       = 0.F;
};

/// Shows the whole playing area in a window of any shape, with bars if needed.
[[nodiscard]] sf::View fittedView(sf::Vector2u windowSize);
} // namespace clasher
