#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>

int main() {
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    float g = 9.81f;         // m/s^2
    const float scale = 15.f;      // pixels per meter
    const float groundY = static_cast<float>(desktop.size.y) - 65.f;
    const float startX = 50.f;     // launch point on screen, pixels
    const float radius = 10.f;
    const float PI = 3.14159265f;

    float speed0 = 20.f;           // launch speed, m/s
    float angleDeg = 45.f;         // launch angle, degrees

    float x = 0.f, height = 0.f;   // meters
    float vx = 0.f, vy = 0.f;      // m/s
    float time = 0.f;
    bool flying = false;

    // TRAIL (1): declare it BEFORE the launch lambda, because the lambda uses it
    sf::VertexArray trail(sf::PrimitiveType::LineStrip);

    auto launch = [&]() {
        float a = angleDeg * PI / 180.f;
        vx = speed0 * std::cos(a);
        vy = speed0 * std::sin(a);
        x = 0.f;
        height = 0.f;
        time = 0.f;
        flying = true;
        trail.clear();      // TRAIL (2): erase the old path on every launch
    };
    launch();

    sf::RenderWindow window(desktop, "Projectile Motion Demo", sf::State::Fullscreen);

    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.openFromFile("/usr/share/fonts/TTF/DejaVuSans.ttf"))
        return 1;
    sf::Text info(font, "", 18);
    info.setPosition({10.f, 10.f});

    sf::CircleShape ball(radius);
    ball.setFillColor(sf::Color::Red);

    sf::RectangleShape ground({static_cast<float>(desktop.size.x), static_cast<float>(desktop.size.y)});
    ground.setPosition({0.f, groundY});
    ground.setFillColor(sf::Color(40, 120, 40));

    sf::Clock clock;
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        // events
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape)
                    window.close();
                if (key->code == sf::Keyboard::Key::R)
                    launch();
                if (key->code == sf::Keyboard::Key::Up)
                    angleDeg = std::min(angleDeg + 5.f, 90.f);
                if (key->code == sf::Keyboard::Key::Down)
                    angleDeg = std::max(angleDeg - 5.f, 0.f);
                if (key->code == sf::Keyboard::Key::Right)
                    speed0 = std::min(speed0 + 1.f, 60.f);
                if (key->code == sf::Keyboard::Key::Left)
                    speed0 = std::max(speed0 - 1.f, 1.f);
                if (key->code == sf::Keyboard::Key::Num1)
                    g = 9.81f;
                if (key->code == sf::Keyboard::Key::Num2)
                    g = 3.72f;
                if (key->code == sf::Keyboard::Key::Num3)
                    g = 24.79f;
            }
        }

        // physics
        if (flying) {
            vy -= g * dt;
            x += vx * dt;
            height += vy * dt;
            time += dt;

            // TRAIL (3): record the ball's center this frame
            trail.append(sf::Vertex{{startX + x * scale,
                                     groundY - height * scale - radius},
                                    sf::Color::Yellow});

            if (height < 0.f) {
                height = 0.f;
                flying = false;
            }
        }

        // drawing
        ball.setPosition({startX + x * scale - radius,
                          groundY - height * scale - 2 * radius});

        char buf[512];
        std::snprintf(buf, sizeof(buf),
              "Angle: %.0f deg   Speed: %.1f m/s\n"
              "Gravity: %.1f m/s^2 "  "\n"
              "Time: %.2f s\nDistance: %.2f m\nHeight: %.2f m\n"
              "[Up/Down] angle  [Left/Right] speed  [R] launch  [Esc] menu\n"
              "Set gravitational force [1] - Earth, [2] - Mars, [3] - Jupiter\n",
              angleDeg, speed0, g, time, x, height);
        info.setString(buf);

        window.clear(sf::Color::Black);
        window.draw(ground);
        window.draw(trail);        // TRAIL (4): draw it before the ball so the ball sits on top
        window.draw(ball);
        window.draw(info);
        window.display();
    }
}