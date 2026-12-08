#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

constexpr float PI = 3.14159265f;
constexpr float HOLD_TIME = 1.5f;  // seconds the waves keep spreading after a run ends

// ---- BEGIN SIMULATION (no SFML in this part, so it can be tested on its own) ----
struct Wave {
    float x;       // where the wavefront was emitted (pixels)
    float t0;      // when it was emitted (seconds)
    float tLeft;   // when it reaches the left observer
    float tRight;  // when it reaches the right observer
    bool doneLeft = false;
    bool doneRight = false;
};

struct Observer {
    float x;                  // position (pixels)
    float flashTime = -10.f;  // time of the most recent wavefront arrival
};

struct World {
    float c;                // wave speed (pixels per second)
    float mach = 0.5f;      // source speed as a multiple of c
    float f0 = 2.f;         // wavefronts emitted per second
    float now = 0.f;
    float emitTimer = 0.f;
    float srcX;
    float startX, endX;
    bool finished = false;
    float finishTime = 0.f;
    std::vector<Wave> waves;
    Observer left, right;

    World(float waveSpeed, float start, float end, float leftX, float rightX)
        : c(waveSpeed), srcX(start), startX(start), endX(end), left{leftX}, right{rightX} {}

    float sourceSpeed() const { return mach * c; }

    void newRun() {
        srcX = startX;
        emitTimer = 0.f;
        finished = false;
        waves.clear();
    }

    void update(float dt, float maxRadius) {
        now += dt;
        if (!finished) {
            const float vs = sourceSpeed();
            srcX += vs * dt;
            emitTimer += dt;
            const float period = 1.f / f0;
            while (emitTimer >= period) {
                emitTimer -= period;
                // the wavefront was emitted emitTimer seconds ago, from where the source was then
                const float te = now - emitTimer;
                const float xe = srcX - vs * emitTimer;
                waves.push_back({xe, te, te + std::fabs(left.x - xe) / c,
                                 te + std::fabs(right.x - xe) / c});
            }
            if (srcX >= endX) {
                finished = true;
                finishTime = now;
            }
        } else if (now - finishTime >= HOLD_TIME) {
            newRun();
        }

        // flash an observer when a wavefront reaches it
        for (Wave& w : waves) {
            if (!w.doneLeft && now >= w.tLeft) {
                w.doneLeft = true;
                left.flashTime = now;
            }
            if (!w.doneRight && now >= w.tRight) {
                w.doneRight = true;
                right.flashTime = now;
            }
        }

        // forget wavefronts that have left the screen
        waves.erase(std::remove_if(waves.begin(), waves.end(),
                                   [&](const Wave& w) { return c * (now - w.t0) > maxRadius; }),
                    waves.end());
    }
};

// Frequency heard by an observer the source is moving TOWARDS.
// Returns -1 when the source is as fast as its own waves or faster (Mach 1 or more).
float heardAhead(float f0, float c, float vs) {
    if (vs >= c)
        return -1.f;
    return f0 * c / (c - vs);
}

// Frequency heard by an observer the source is moving AWAY from.
float heardBehind(float f0, float c, float vs) {
    return f0 * c / (c + vs);
}
// ---- END SIMULATION ----

// A thick line from "from" to "to".
void drawLine(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to,
              float thickness, sf::Color color) {
    sf::Vector2f d = to - from;
    sf::RectangleShape line({std::hypot(d.x, d.y), thickness});
    line.setOrigin({0.f, thickness / 2.f});
    line.setPosition(from);
    line.setRotation(sf::radians(std::atan2(d.y, d.x)));
    line.setFillColor(color);
    window.draw(line);
}

// Blends color a towards color b (t = 0 gives a, t = 1 gives b).
sf::Color mix(sf::Color a, sf::Color b, float t) {
    auto channel = [t](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>(x + (y - x) * t);
    };
    return sf::Color(channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b));
}

int main() {
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    sf::RenderWindow window(desktop, "Doppler Effect", sf::State::Fullscreen);
    window.setFramerateLimit(60);

    const float winW = static_cast<float>(window.getSize().x);
    const float winH = static_cast<float>(window.getSize().y);
    const float cy = winH / 2.f;      // everything happens on this horizontal line
    const float c = 0.2f * winW;      // wave speed: crosses the screen in 5 seconds

    World world(c, 0.3f * winW, 0.7f * winW, 0.08f * winW, 0.92f * winW);

    sf::Font font;
    if (!font.openFromFile("/usr/share/fonts/TTF/DejaVuSans.ttf"))
        return 1;

    sf::Text info(font, "", 20);
    info.setPosition({20.f, 20.f});
    sf::Text label(font, "", 22);
    sf::Text controls(font,
                      "Up/Down: source speed   Left/Right: emission rate   1-4: presets   "
                      "Space: pause   R: restart   Esc: menu",
                      15);
    controls.setFillColor(sf::Color(170, 170, 170));
    controls.setPosition({20.f, winH - 35.f});

    sf::CircleShape ring;
    ring.setPointCount(120);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineThickness(2.f);

    sf::CircleShape dot;
    const sf::Color behindColor(80, 200, 255);   // left observer
    const sf::Color aheadColor(255, 170, 60);    // right observer
    const sf::Color sourceColor(255, 80, 80);

    // draws an observer; it grows and turns white for a moment whenever a wavefront arrives
    auto drawObserver = [&](const Observer& o, sf::Color base) {
        float flash = std::clamp(1.f - (world.now - o.flashTime) / 0.2f, 0.f, 1.f);
        float radius = 14.f + 14.f * flash;
        dot.setRadius(radius);
        dot.setOrigin({radius, radius});
        dot.setPosition({o.x, cy});
        dot.setFillColor(mix(base, sf::Color::White, flash));
        window.draw(dot);
    };

    auto drawLabel = [&](const std::string& text, float x, sf::Color color) {
        label.setString(text);
        label.setFillColor(color);
        label.setPosition({x - label.getLocalBounds().size.x / 2.f, cy - 95.f});
        window.draw(label);
    };

    bool paused = false;
    sf::Clock clock;
    while (window.isOpen()) {
        float dt = std::min(clock.restart().asSeconds(), 0.05f);

        // ---- events ----
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                switch (key->code) {
                    case sf::Keyboard::Key::Escape: window.close(); break;
                    case sf::Keyboard::Key::Space:  paused = !paused; break;
                    case sf::Keyboard::Key::R:      world.newRun(); break;
                    case sf::Keyboard::Key::Up:
                        world.mach = std::min(world.mach + 0.1f, 2.f);
                        break;
                    case sf::Keyboard::Key::Down:
                        world.mach = std::max(world.mach - 0.1f, 0.f);
                        break;
                    case sf::Keyboard::Key::Right: world.f0 = std::min(world.f0 + 1.f, 8.f); break;
                    case sf::Keyboard::Key::Left:  world.f0 = std::max(world.f0 - 1.f, 1.f); break;
                    case sf::Keyboard::Key::Num1: world.mach = 0.f; break;
                    case sf::Keyboard::Key::Num2: world.mach = 0.5f; break;
                    case sf::Keyboard::Key::Num3: world.mach = 1.f; break;
                    case sf::Keyboard::Key::Num4: world.mach = 1.5f; break;
                    default: break;
                }
                world.mach = std::round(world.mach * 10.f) / 10.f;  // keep it at 0.1 steps
            }
        }

        // ---- physics ----
        if (!paused)
            world.update(dt, winW);

        const float vs = world.sourceSpeed();
        const bool sonic = std::fabs(world.mach - 1.f) < 0.05f;
        const float ahead = heardAhead(world.f0, c, vs);
        const float behind = heardBehind(world.f0, c, vs);

        // ---- drawing ----
        window.clear(sf::Color(12, 14, 24));
        drawLine(window, {world.startX, cy}, {world.endX, cy}, 1.f, sf::Color(255, 255, 255, 50));

        // Mach cone: the straight front that forms when the source outruns its own waves
        if (world.mach > 1.05f && world.srcX > world.startX) {
            float mu = std::asin(1.f / world.mach);  // half-angle of the cone
            float len = std::min((world.srcX - world.startX) / std::cos(mu), 0.6f * winW);
            sf::Vector2f tip(world.srcX, cy);
            sf::Color coneColor(255, 255, 255, 170);
            drawLine(window, tip, tip + sf::Vector2f(-std::cos(mu), -std::sin(mu)) * len, 3.f, coneColor);
            drawLine(window, tip, tip + sf::Vector2f(-std::cos(mu), std::sin(mu)) * len, 3.f, coneColor);
        }

        // wavefronts: circles that grow at the wave speed and fade with distance
        for (const Wave& w : world.waves) {
            float r = c * (world.now - w.t0);
            float fade = std::clamp(1.f - r / winW, 0.f, 1.f);
            ring.setRadius(r);
            ring.setOrigin({r, r});
            ring.setPosition({w.x, cy});
            ring.setOutlineColor(sf::Color(150, 200, 255, static_cast<std::uint8_t>(40.f + 215.f * fade)));
            window.draw(ring);
        }

        drawObserver(world.left, behindColor);
        drawObserver(world.right, aheadColor);

        sf::CircleShape source(12.f);
        source.setOrigin({12.f, 12.f});
        source.setPosition({world.srcX, cy});
        source.setFillColor(sourceColor);
        window.draw(source);

        // ---- text ----
        char line[256];
        std::string aheadText;
        if (sonic)
            aheadText = "infinite: the waves pile up into one shock front";
        else if (ahead < 0.f) {
            std::snprintf(line, sizeof(line), "nothing (the source outruns its waves)\n"
                                              "  Mach cone half-angle: %.0f deg",
                          std::asin(1.f / world.mach) * 180.f / PI);
            aheadText = line;
        } else {
            std::snprintf(line, sizeof(line), "%.1f Hz", ahead);
            aheadText = line;
        }

        std::string text;
        std::snprintf(line, sizeof(line), "Wave speed:     c  = %.0f px/s\n", c);
        text += line;
        std::snprintf(line, sizeof(line), "Source speed:   vs = %.0f px/s   (Mach %.1f)\n", vs, world.mach);
        text += line;
        std::snprintf(line, sizeof(line), "Emission rate:  f0 = %.0f Hz\n\n", world.f0);
        text += line;
        text += "Heard by the observer AHEAD (right):\n  " + aheadText + "\n";
        std::snprintf(line, sizeof(line), "Heard by the observer BEHIND (left):\n  %.1f Hz\n\n", behind);
        text += line;
        text += "ahead:   f = f0 * c / (c - vs)\nbehind:  f = f0 * c / (c + vs)\n";
        if (paused)
            text += "\n[PAUSED]";
        info.setString(text);
        window.draw(info);

        std::snprintf(line, sizeof(line), "BEHIND\n%.1f Hz", behind);
        drawLabel(line, world.left.x, behindColor);
        if (ahead >= 0.f)
            std::snprintf(line, sizeof(line), "AHEAD\n%.1f Hz", ahead);
        else
            std::snprintf(line, sizeof(line), "AHEAD\n-");
        drawLabel(line, world.right.x, aheadColor);

        window.draw(controls);
        window.display();
    }
}