// SnakeGame.cpp
// Single-file SFML snake game (C++17). Build with:
// g++ -std=c++17 -O2 SnakeGame.cpp -o snake -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <deque>
#include <random>
#include <string>
#include <chrono>
#include <iostream>

using namespace std::chrono;
using u32 = unsigned int;

struct Vec2i { int x, y; };
enum class Dir { Up, Down, Left, Right };

int const CELL = 20;           // pixel size of cell
int const COLUMNS = 32;        // board size -> 32 * 20 = 640px
int const ROWS = 24;           // 24 * 20 = 480px
int const WINDOW_W = COLUMNS * CELL;
int const WINDOW_H = ROWS * CELL;

class SnakeGame {
public:
    SnakeGame()
    : engine(std::random_device{}()),
      distX(0, COLUMNS-1),
      distY(0, ROWS-1),
      window(sf::VideoMode(WINDOW_W, WINDOW_H), "Snake (SFML)"),
      score(0), level(1), ticksPerMove(10), tickCounter(0), alive(true)
    {
        reset();
        if (eatBuf.loadFromFile("eat.wav")) { eatSound.setBuffer(eatBuf); }
        if (deadBuf.loadFromFile("gameover.wav")) { deadSound.setBuffer(deadBuf); }
        font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"); // fallback may vary
        hud.setFont(font);
        hud.setCharacterSize(18);
        hud.setFillColor(sf::Color::White);
        window.setFramerateLimit(120);
    }

    void reset() {
        snake.clear();
        snake.push_back({COLUMNS/2, ROWS/2});
        direction = Dir::Right;
        placeFood();
        score = 0; level = 1; ticksPerMove = 12; tickCounter = 0; alive = true;
        lastMove = high_resolution_clock::now();
    }

    void run() {
        sf::Clock clock;
        while (window.isOpen()) {
            processEvents();
            if (!alive) {
                // allow restart with R, exit with Escape
                render();
                continue;
            }
            // tick handling: control speed by ticksPerMove
            if (clock.getElapsedTime().asMilliseconds() > 16) {
                clock.restart();
                tickCounter++;
                if (tickCounter >= ticksPerMove) {
                    update();
                    tickCounter = 0;
                }
                render();
            }
        }
    }

private:
    std::deque<Vec2i> snake;
    Vec2i food;
    Dir direction;
    std::mt19937 engine;
    std::uniform_int_distribution<int> distX, distY;
    sf::RenderWindow window;
    int score, level;
    int ticksPerMove; // lower -> faster
    int tickCounter;
    bool alive;
    high_resolution_clock::time_point lastMove;

    // audio
    sf::SoundBuffer eatBuf, deadBuf;
    sf::Sound eatSound, deadSound;

    // HUD
    sf::Font font;
    sf::Text hud;

    void processEvents() {
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) window.close();
            if (e.type == sf::Event::KeyPressed) {
                if (alive) {
                    if (e.key.code == sf::Keyboard::Up    && direction != Dir::Down)  direction = Dir::Up;
                    if (e.key.code == sf::Keyboard::Down  && direction != Dir::Up)    direction = Dir::Down;
                    if (e.key.code == sf::Keyboard::Left  && direction != Dir::Right) direction = Dir::Left;
                    if (e.key.code == sf::Keyboard::Right && direction != Dir::Left)  direction = Dir::Right;
                } else {
                    if (e.key.code == sf::Keyboard::R) reset();
                }
                if (e.key.code == sf::Keyboard::Escape) window.close();
            }
        }
    }

    void placeFood() {
        while (true) {
            Vec2i f{ distX(engine), distY(engine) };
            bool collide = false;
            for (auto &s : snake) if (s.x == f.x && s.y == f.y) { collide = true; break; }
            if (!collide) { food = f; return; }
        }
    }

    void update() {
        if (!alive) return;
        // compute new head
        Vec2i head = snake.front();
        switch(direction) {
            case Dir::Up:    head.y -= 1; break;
            case Dir::Down:  head.y += 1; break;
            case Dir::Left:  head.x -= 1; break;
            case Dir::Right: head.x += 1; break;
        }

        // wrap-around or wall collision? Choose wall collision here (game over)
        if (head.x < 0 || head.x >= COLUMNS || head.y < 0 || head.y >= ROWS) { die(); return; }

        // self-collision
        for (size_t i=0;i<snake.size();++i) {
            if (snake[i].x == head.x && snake[i].y == head.y) { die(); return; }
        }

        // move
        snake.push_front(head);
        if (head.x == food.x && head.y == food.y) {
            score += 10;
            if (eatSound.getBuffer()) eatSound.play();
            placeFood();
            // level up every 30 points => speed up
            int newLevel = 1 + score / 30;
            if (newLevel > level) {
                level = newLevel;
                // speed up: reduce ticksPerMove but keep minimum
                ticksPerMove = std::max(3, ticksPerMove - 1);
            }
        } else {
            snake.pop_back();
        }
    }

    void die() {
        alive = false;
        if (deadSound.getBuffer()) deadSound.play();
    }

    void render() {
        window.clear(sf::Color(20, 20, 30));

        // draw food
        sf::RectangleShape cell(sf::Vector2f(CELL-1, CELL-1));
        cell.setFillColor(sf::Color::Red);
        cell.setPosition((float)food.x * CELL, (float)food.y * CELL);
        window.draw(cell);

        // draw snake
        bool headDrawn=false;
        for (size_t i=0;i<snake.size();++i) {
            if (!headDrawn) { cell.setFillColor(sf::Color::Green); headDrawn=true; }
            else cell.setFillColor(sf::Color(100, 200, 100));
            cell.setPosition((float)snake[i].x * CELL, (float)snake[i].y * CELL);
            window.draw(cell);
        }

        // HUD
        hud.setString("Score: " + std::to_string(score) + "   Level: " + std::to_string(level) +
                      (alive ? "" : "   [Game Over] Press R to restart"));
        hud.setPosition(6, 6);
        window.draw(hud);

        window.display();
    }
};

int main() {
    try {
        SnakeGame game;
        game.run();
    } catch (std::exception &e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
