# Lines Clasher

[![CI](https://github.com/Quantumcluse/Lines-Clasher/actions/workflows/ci.yml/badge.svg)](https://github.com/Quantumcluse/Lines-Clasher/actions/workflows/ci.yml)

Two riders leave solid trails behind them. Hit a trail or a wall and you lose the round; the first
to three wins takes the match. Play a friend on one keyboard, or a computer player that looks ahead.

Written in C++20 with SFML 3. It started as a project for a Data Structures and Algorithms course.

![A round against the computer](docs/screenshots/play.png)

## Play

| | Red | Green |
|---|---|---|
| Steer | Arrow keys (and W A S D against the computer) | W A S D |

`Esc` or `P` pauses, `M` mutes. Menus work with the mouse or the keyboard.

## Build

You need CMake 3.24 or newer and a C++20 compiler. CMake uses an installed SFML 3 if it finds one.
Otherwise it downloads and compiles SFML 3.1, which takes a few minutes the first time.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The game is `build/bin/lines_clasher` (with Visual Studio, `build/bin/Release/lines_clasher.exe`).
The build copies the `assets` folder next to it.

On Debian or Ubuntu, install what SFML needs first:

```bash
sudo apt install libgl1-mesa-dev libegl1-mesa-dev libudev-dev libx11-dev libxcursor-dev libxi-dev libxrandr-dev \
  libfreetype-dev libharfbuzz-dev libflac-dev libvorbis-dev
```

## Data structures and algorithms

| Where | What | Why |
|---|---|---|
| `Grid` | The 80 × 60 arena in one flat array | A collision check is one O(1) lookup, however long the trails are |
| `TurnQueue` | Ring buffer of the next three turns | Two keys pressed between two moves are both kept, which makes quick U-turns possible |
| `divide` | Breadth-first search from both heads at once | Finds which squares each side reaches first, visiting every square at most once |
| `Bot` | Minimax with alpha-beta pruning, three moves ahead | Scores the final positions with `divide` and picks the move with the best guaranteed result |

The search works on a copy of the arena with a blocked border, so a step needs no bounds check,
and it marks visited squares with the number of the current search, so nothing is cleared between
searches. On the development PC a decision takes 1.6 ms (median) and 12 ms (99th percentile); the
game makes one move every 55 ms.

Known limits: both riders move at the same time, but the search assumes the opponent answers after
seeing the bot's move, so the bot plays cautiously. When the arena is cut in two it compares the
areas, but does not plan how to fill its own side perfectly.

## Structure

| Folder | Contents |
|---|---|
| `src/game` | Rules and computer player, in plain C++ without SFML |
| `src/ui` | Screens, drawing, sound and asset loading |
| `tests` | Rules, computer player and screens |
| `tools` | Renders the screenshots on this page |
| `assets` | Images, font and sounds of the original project |

## Test

```bash
ctest --test-dir build -C Release --output-on-failure --parallel 3
```

The tests cover the rules, check that the bot never hits a wall while it has another move and that
it beats a simple opponent, and click through the screens without opening a window. CI builds with
warnings as errors on Linux (GCC) and Windows (MSVC). Sound is only checked by ear.

## Credits

The font is [Pixelade](https://www.dafont.com/pixelade.font) by Josep Patau i Bellart, which its
author released as "publishware": free to use, and he asks to be sent the works made with it.

![Menu](docs/screenshots/menu.png)
