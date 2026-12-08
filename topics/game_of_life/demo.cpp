#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cstdio>
#include <optional>
#include <random>
#include <vector>

int COLS = 80;             // set at startup from the screen size
int ROWS = 60;
constexpr int CELL = 10;   // pixels per cell
constexpr int BAR_H = 40;  // status bar under the grid

using Grid = std::vector<unsigned char>;  // 1 = alive, 0 = dead

int cellIndex(int x, int y) { return y * COLS + x; }

// The grid wraps around: the left edge touches the right, the top touches the bottom.
int countNeighbours(const Grid& g, int x, int y) {
    int n = 0;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0)
                continue;
            int nx = (x + dx + COLS) % COLS;
            int ny = (y + dy + ROWS) % ROWS;
            n += g[cellIndex(nx, ny)];
        }
    }
    return n;
}

// Reads from "cur", writes into "next". Two grids are essential: if we changed
// cells in place, later cells would see already-updated neighbours.
void step(const Grid& cur, Grid& next) {
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            int n = countNeighbours(cur, x, y);
            bool alive = cur[cellIndex(x, y)] == 1;
            bool willLive = alive ? (n == 2 || n == 3) : (n == 3);
            next[cellIndex(x, y)] = willLive ? 1 : 0;
        }
    }
}

void randomize(Grid& g, std::mt19937& rng) {
    std::bernoulli_distribution coin(0.25);  // 25% of cells start alive
    for (auto& c : g)
        c = coin(rng) ? 1 : 0;
}

void stampGlider(Grid& g, int cx, int cy) {
    const int cells[5][2] = {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}};
    for (const auto& c : cells) {
        int x = (cx + c[0]) % COLS;
        int y = (cy + c[1]) % ROWS;
        g[cellIndex(x, y)] = 1;
    }
}

int main() {
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    COLS = static_cast<int>(desktop.size.x) / CELL;
    ROWS = (static_cast<int>(desktop.size.y) - BAR_H) / CELL;

    sf::RenderWindow window(desktop, "Conway's Game of Life", sf::State::Fullscreen);
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.openFromFile("/usr/share/fonts/TTF/DejaVuSans.ttf"))
        return 1;

    sf::Text status(font, "", 14);
    status.setPosition({8.f, static_cast<float>(ROWS * CELL) + 4.f});
    sf::Text controls(font,
                      "LMB draw  RMB erase  Space pause  N step  G glider  "
                      "R random  C clear  Up/Down speed",
                      13);
    controls.setPosition({8.f, static_cast<float>(ROWS * CELL) + 22.f});
    controls.setFillColor(sf::Color(150, 150, 150));

    Grid cells(COLS * ROWS, 0);
    Grid next(COLS * ROWS, 0);
    std::mt19937 rng(std::random_device{}());

    const float speeds[] = {1.f, 2.f, 5.f, 10.f, 20.f, 40.f};  // generations per second
    int speedIndex = 3;
    bool paused = true;     // start paused so the user can draw first
    int generation = 0;
    float accumulator = 0.f;

    stampGlider(cells, 5, 5);

    sf::Clock clock;
    while (window.isOpen()) {
        float dt = std::min(clock.restart().asSeconds(), 0.1f);

        // ---- events ----
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                switch (key->code) {
                    case sf::Keyboard::Key::Escape:
                        window.close();
                        break;
                    case sf::Keyboard::Key::Space:
                        paused = !paused;
                        break;
                    case sf::Keyboard::Key::N:
                        step(cells, next);
                        cells.swap(next);
                        ++generation;
                        break;
                    case sf::Keyboard::Key::C:
                        std::fill(cells.begin(), cells.end(), 0);
                        generation = 0;
                        break;
                    case sf::Keyboard::Key::R:
                        randomize(cells, rng);
                        generation = 0;
                        break;
                    case sf::Keyboard::Key::G: {
                        sf::Vector2i m = sf::Mouse::getPosition(window);
                        stampGlider(cells, std::clamp(m.x / CELL, 0, COLS - 1),
                                    std::clamp(m.y / CELL, 0, ROWS - 1));
                        break;
                    }
                    case sf::Keyboard::Key::Up:
                        speedIndex = std::min(speedIndex + 1, 5);
                        break;
                    case sf::Keyboard::Key::Down:
                        speedIndex = std::max(speedIndex - 1, 0);
                        break;
                    default:
                        break;
                }
            }
        }

        // ---- drawing with the mouse (checked every frame so dragging works) ----
        if (window.hasFocus()) {
            bool left = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
            bool right = sf::Mouse::isButtonPressed(sf::Mouse::Button::Right);
            if (left || right) {
                sf::Vector2i m = sf::Mouse::getPosition(window);
                if (m.x >= 0 && m.x < (COLS * CELL) && m.y >= 0 && m.y < (ROWS * CELL))
                    cells[cellIndex(m.x / CELL, m.y / CELL)] = left ? 1 : 0;
            }
        }

        // ---- simulation timing ----
        // Collect elapsed time and run a generation each time a full interval passes.
        if (!paused) {
            accumulator += dt;
            float interval = 1.f / speeds[speedIndex];
            while (accumulator >= interval) {
                step(cells, next);
                cells.swap(next);
                ++generation;
                accumulator -= interval;
            }
        } else {
            accumulator = 0.f;
        }

        // ---- drawing ----
        // One VertexArray holds every live cell, so we only make a single draw call.
        sf::VertexArray alive(sf::PrimitiveType::Triangles);
        const sf::Color cellColor(120, 230, 120);
        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                if (cells[cellIndex(x, y)] == 0)
                    continue;
                float x0 = static_cast<float>(x * CELL + 1);
                float y0 = static_cast<float>(y * CELL + 1);
                float x1 = x0 + CELL - 2;
                float y1 = y0 + CELL - 2;
                alive.append(sf::Vertex{{x0, y0}, cellColor});
                alive.append(sf::Vertex{{x1, y0}, cellColor});
                alive.append(sf::Vertex{{x0, y1}, cellColor});
                alive.append(sf::Vertex{{x1, y0}, cellColor});
                alive.append(sf::Vertex{{x1, y1}, cellColor});
                alive.append(sf::Vertex{{x0, y1}, cellColor});
            }
        }

        char buf[128];
        std::snprintf(buf, sizeof(buf), "Generation: %d   Alive: %d   Speed: %.0f gen/s   [%s]",
                      generation,
                      static_cast<int>(std::count(cells.begin(), cells.end(), 1)),
                      speeds[speedIndex], paused ? "PAUSED" : "RUNNING");
        status.setString(buf);

        window.clear(sf::Color(20, 20, 30));
        window.draw(alive);
        window.draw(status);
        window.draw(controls);
        window.display();
    }
}