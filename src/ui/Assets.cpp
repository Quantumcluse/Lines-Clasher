#include "ui/Assets.hpp"

namespace clasher
{
namespace fs = std::filesystem;

namespace
{
void require(bool loaded, const fs::path& file)
{
    if (!loaded)
        throw AssetError("Cannot load " + file.string());
}
} // namespace

Assets::Assets(const fs::path& folder)
{
    const auto load = [&](auto& asset, const char* name) { require(asset.loadFromFile(folder / name), folder / name); };
    const auto open = [&](auto& asset, const char* name) { require(asset.openFromFile(folder / name), folder / name); };
    open(font, "fonts/Pixelade.ttf");
    load(background, "images/background.jpg");
    load(button, "images/button.png");
    load(buttonHover, "images/button-hover.png");
    load(click, "sounds/click.wav");
    load(gameOver, "sounds/gameover.wav");
    open(menuMusic, "sounds/menu.wav");
    open(gameMusic, "sounds/ingame.wav");
    font.setSmooth(false);
    menuMusic.setLooping(true);
    gameMusic.setLooping(true);
    menuMusic.setVolume(50.F);
    gameMusic.setVolume(40.F);
}

fs::path Assets::find(const fs::path& program)
{
    const fs::path beside = program.parent_path() / "assets";
    std::error_code ignored;
    return fs::is_directory(beside, ignored) ? beside : fs::path("assets");
}
} // namespace clasher
