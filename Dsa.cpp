#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <string>
#include <stack>
#include <vector>
#include <algorithm>

using namespace sf;
using namespace std;

// Define screen dimensions
const int W = 800, H = 600;

// Class for player
class player {
public:
    int x, y, dir;
    Color color;
    player(Color c) : color(c), dir(0) {
        x = W / 2;
        y = H / 2;
    }

    void tick() {
        if (dir == 0) y++;  // Down
        if (dir == 1) x--;  // Left
        if (dir == 2) x++;  // Right
        if (dir == 3) y--;  // Up
    }
};

// Button class for handling button clicks
class Button {
public:
    RectangleShape shape;
    Text text;
    bool isHovered;

    Button(float x, float y, float width, float height, Font& font, string label) {
        shape.setPosition(x, y);
        shape.setSize(Vector2f(width, height));
        shape.setFillColor(Color::Green);

        text.setFont(font);
        text.setString(label);
        text.setCharacterSize(30);
        text.setFillColor(Color::White);
        text.setPosition(x + (width - text.getLocalBounds().width) / 2, y + (height - text.getLocalBounds().height) / 2);
        isHovered = false;
    }

    void checkHover(Vector2i mousePos) {
        if (shape.getGlobalBounds().contains(Vector2f(mousePos))) {
            shape.setFillColor(Color::Yellow);
            isHovered = true;
        }
        else {
            shape.setFillColor(Color::Green);
            isHovered = false;
        }
    }

    void draw(RenderWindow& window) {
        window.draw(shape);
        window.draw(text);
    }
};

// Function to play background music and sound
void playSoundStack(stack<Sound>& soundStack, Sound& menuSound) {
    soundStack.push(menuSound);
    soundStack.top().play();
}

// Game Over screen function
void gameOver(RenderWindow& window, Button& restartButton, Button& menuButton, Sprite& sBackground, string winner, Font& font2, Sound& gameoverSound, Sound& ingameSound, Sound& menuSound, stack<Sound>& soundStack) {
    window.clear();
    Text gameOverText;
    gameOverText.setFont(font2);
    gameOverText.setString(winner);
    gameOverText.setCharacterSize(50);
    gameOverText.setFillColor(Color::Red);
    gameOverText.setPosition(W / 2 - gameOverText.getLocalBounds().width / 2, H / 3);

    restartButton.draw(window);
    menuButton.draw(window);
    window.draw(sBackground);
    window.draw(gameOverText);
    window.display();
}

// Start the game function based on the mode selected (1-player or 2-player)
void startGame(RenderWindow& window, bool isOnePlayer) {
    player p1(Color::Red), p2(Color::Green);
    vector<vector<bool>> field(W / 10, vector<bool>(H / 10, false));

    if (isOnePlayer) {
        p2.color = Color::Transparent;  // Hide player 2 for 1-player mode
    }

    // Game loop
    while (window.isOpen()) {
        Event e;
        while (window.pollEvent(e)) {
            if (e.type == Event::Closed) {
                window.close();
            }
        }

        if (Keyboard::isKeyPressed(Keyboard::Left)) if (p1.dir != 2) p1.dir = 1;
        if (Keyboard::isKeyPressed(Keyboard::Right)) if (p1.dir != 1) p1.dir = 2;
        if (Keyboard::isKeyPressed(Keyboard::Up)) if (p1.dir != 0) p1.dir = 3;
        if (Keyboard::isKeyPressed(Keyboard::Down)) if (p1.dir != 3) p1.dir = 0;

        if (!isOnePlayer) {
            if (Keyboard::isKeyPressed(Keyboard::A)) if (p2.dir != 2) p2.dir = 1;
            if (Keyboard::isKeyPressed(Keyboard::D)) if (p2.dir != 1) p2.dir = 2;
            if (Keyboard::isKeyPressed(Keyboard::W)) if (p2.dir != 0) p2.dir = 3;
            if (Keyboard::isKeyPressed(Keyboard::S)) if (p2.dir != 3) p2.dir = 0;
        }

        p1.tick();
        if (!isOnePlayer) p2.tick();

        // Check for collision
        if (field[p1.x / 10][p1.y / 10] || (isOnePlayer && field[p2.x / 10][p2.y / 10])) {
            string winner = isOnePlayer ? "Green Player" : "Game Over!";
            gameOver(window, Button(100, 400, 200, 50, font2, "Restart"), Button(100, 500, 200, 50, font2, "Menu"), Sprite(), winner, font2, Sound(), Sound(), Sound(), stack<Sound>());
            break;
        }

        field[p1.x / 10][p1.y / 10] = true;
        if (!isOnePlayer) field[p2.x / 10][p2.y / 10] = true;

        window.clear();
        window.display();
    }
}

// Choose game mode function (1-player or 2-player)
void chooseGameMode(RenderWindow& window, Button& onePlayerButton, Button& twoPlayerButton, Sprite& sBackground, Font& font2, Sound& menuSound, stack<Sound>& soundStack) {
    Text title;
    title.setFont(font2);
    title.setString("Choose Game Mode");
    title.setCharacterSize(70);
    title.setFillColor(Color(95, 137, 169));
    title.setStyle(Text::Bold);
    title.setPosition(W / 2 - title.getLocalBounds().width / 2, H / 6);

    playSoundStack(soundStack, menuSound);  // Use the stack to manage the menu sound

    bool gameModeSelected = false;
    bool isOnePlayer = false; // Flag to check if 1-player mode is selected

    while (window.isOpen() && !gameModeSelected) {
        Event e;
        while (window.pollEvent(e)) {
            if (e.type == Event::Closed) {
                soundStack.top().stop();
                window.close();
            }
        }

        Vector2i mousePos = Mouse::getPosition(window);

        onePlayerButton.checkHover(mousePos);
        twoPlayerButton.checkHover(mousePos);

        if (Mouse::isButtonPressed(Mouse::Left)) {
            if (onePlayerButton.isHovered) {
                isOnePlayer = true; // 1-player mode selected
                gameModeSelected = true;
            }
            else if (twoPlayerButton.isHovered) {
                isOnePlayer = false; // 2-player mode selected
                gameModeSelected = true;
            }
        }

        window.clear();
        window.draw(sBackground);
        window.draw(title);
        onePlayerButton.draw(window);
        twoPlayerButton.draw(window);
        window.display();
    }

    // Now that the mode is selected, pass the mode to the game initialization.
    startGame(window, isOnePlayer);  // Start the game with the selected mode
}

int main() {
    RenderWindow window(VideoMode(W, H), "Snake Game");

    // Load font and sound
    Font font2;
    if (!font2.loadFromFile("arial.ttf")) {
        cout << "Error loading font!" << endl;
        return -1;
    }

    SoundBuffer menuSoundBuffer;
    if (!menuSoundBuffer.loadFromFile("menu_sound.wav")) {
        cout << "Error loading sound!" << endl;
        return -1;
    }
    Sound menuSound(menuSoundBuffer);

    // Buttons for 1-player and 2-player
    Button onePlayerButton(W / 2 - 150, H / 2 - 100, 300, 50, font2, "1 Player");
    Button twoPlayerButton(W / 2 - 150, H / 2, 300, 50, font2, "2 Player");

    stack<Sound> soundStack;

    // Background sprite (optional)
    Sprite sBackground;

    // Start the game mode selection screen
    chooseGameMode(window, onePlayerButton, twoPlayerButton, sBackground, font2, menuSound, soundStack);

    return 0;
}
