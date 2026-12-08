#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <optional>
#include <string>

constexpr float HISTORY_SECONDS = 12.f;  // how much of the past is kept for the graphs
constexpr float GRAPH_SECONDS = 10.f;    // how much time the graphs show at once

// ---- BEGIN SIMULATION (no SFML in this part, so it can be tested on its own) ----
struct Sample {
    float t;  // time (s)
    float v;  // capacitor voltage (V)
    float i;  // current (mA)
};

struct Circuit {
    float V0 = 9.f;        // battery voltage (V)
    float R = 10.f;        // resistance (kOhm)
    float C = 100.f;       // capacitance (uF)
    bool charging = true;  // true: battery connected, false: battery bypassed
    float vc = 0.f;        // voltage across the capacitor (V)
    float now = 0.f;       // time since the start (s)
    float segStart = 0.f;  // when the current exponential curve began (s)
    std::deque<Sample> history;

    float tau() const { return R * C / 1000.f; }            // kOhm * uF = ms, so divide by 1000
    float target() const { return charging ? V0 : 0.f; }    // the voltage the capacitor heads towards
    float current() const { return (target() - vc) / R; }   // mA, positive while charging
    float energy() const { return 0.5f * C * vc * vc; }     // uJ

    void startSegment() { segStart = now; }
    void setCharging(bool on) {
        charging = on;
        startSegment();
    }
    void reset() {
        vc = 0.f;
        charging = true;
        now = 0.f;
        segStart = 0.f;
        history.clear();
    }

    void update(float dt) {
        now += dt;
        // Exact solution for one time step: the voltage covers a fixed fraction of the
        // remaining distance to the target, however large dt is.
        vc = target() + (vc - target()) * std::exp(-dt / tau());
        history.push_back({now, vc, current()});
        while (!history.empty() && history.front().t < now - HISTORY_SECONDS)
            history.pop_front();
    }
};
// ---- END SIMULATION ----

struct Rect {
    float x, y, w, h;
};

enum class Align { Left, Center, Right };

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
    sf::RenderWindow window(desktop, "RC Circuit", sf::State::Fullscreen);
    window.setFramerateLimit(60);

    const float winW = static_cast<float>(window.getSize().x);
    const float winH = static_cast<float>(window.getSize().y);

    sf::Font font;
    if (!font.openFromFile("/usr/share/fonts/TTF/DejaVuSans.ttf"))
        return 1;

    sf::Text info(font, "", 19);
    sf::Text label(font, "", 14);
    sf::Text controls(font,
                      "Space: switch   Up/Down: resistance R   Left/Right: capacitance C   "
                      "1-4: presets   Enter: empty the capacitor   P: pause   Esc: menu",
                      15);
    controls.setFillColor(sf::Color(170, 170, 170));
    controls.setPosition({20.f, winH - 35.f});

    // ---- layout ----
    const float x0 = 0.08f * winW, x1 = 0.34f * winW;      // circuit loop
    const float y0 = 0.22f * winH, y1 = 0.56f * winH;
    const float xmid = (x0 + x1) / 2.f, ymid = (y0 + y1) / 2.f;
    const float loopW = x1 - x0, loopH = y1 - y0;
    const float loopLen = 2.f * (loopW + loopH);
    const Rect voltageGraph{0.46f * winW, 0.10f * winH, 0.50f * winW, 0.34f * winH};
    const Rect currentGraph{0.46f * winW, 0.56f * winH, 0.50f * winW, 0.30f * winH};
    info.setPosition({0.04f * winW, y1 + 0.07f * winH});

    const sf::Color bg(12, 14, 24);
    const sf::Color wireColor(140, 150, 180);
    const sf::Color voltageColor(80, 200, 255);
    const sf::Color currentColor(255, 170, 60);

    Circuit circuit;

    // draws text at (x, y), aligned left, centered or right of x
    auto put = [&](const std::string& s, float x, float y, sf::Color color,
                   unsigned size = 14, Align align = Align::Left) {
        label.setString(s);
        label.setCharacterSize(size);
        label.setFillColor(color);
        float w = label.getLocalBounds().size.x;
        float px = align == Align::Left ? x : (align == Align::Center ? x - w / 2.f : x - w);
        label.setPosition({px, y});
        window.draw(label);
    };

    // a rectangle in the background color: hides whatever is drawn under a component
    auto mask = [&](sf::Vector2f center, float w, float h) {
        sf::RectangleShape m({w, h});
        m.setOrigin({w / 2.f, h / 2.f});
        m.setPosition(center);
        m.setFillColor(bg);
        window.draw(m);
    };

    // position on the loop after travelling s pixels clockwise from the bottom-left corner
    auto pathPos = [&](float s) -> sf::Vector2f {
        s = std::fmod(s, loopLen);
        if (s < 0.f)
            s += loopLen;
        if (s < loopH) return {x0, y1 - s};  // up the left side
        s -= loopH;
        if (s < loopW) return {x0 + s, y0};  // along the top
        s -= loopW;
        if (s < loopH) return {x1, y0 + s};  // down the right side
        s -= loopH;
        return {x1 - s, y1};                 // back along the bottom
    };

    // background, horizontal grid lines and border of a graph
    auto drawFrame = [&](Rect r, int rows) {
        sf::RectangleShape box({r.w, r.h});
        box.setPosition({r.x, r.y});
        box.setFillColor(sf::Color(20, 22, 34));
        box.setOutlineColor(sf::Color(90, 95, 120));
        box.setOutlineThickness(1.f);
        window.draw(box);
        for (int k = 1; k < rows; ++k) {
            float y = r.y + r.h * static_cast<float>(k) / static_cast<float>(rows);
            drawLine(window, {r.x, y}, {r.x + r.w, y}, 1.f, sf::Color(255, 255, 255, 30));
        }
    };

    // one curve (voltage or current) over time, three pixels thick
    auto drawCurve = [&](Rect r, float tMin, float tMax, float yMin, float yMax,
                         bool useVoltage, sf::Color color) {
        for (float offset : {-1.f, 0.f, 1.f}) {
            sf::VertexArray strip(sf::PrimitiveType::LineStrip);
            for (const Sample& s : circuit.history) {
                if (s.t < tMin)
                    continue;
                float value = useVoltage ? s.v : s.i;
                float px = r.x + (s.t - tMin) / (tMax - tMin) * r.w;
                float py = r.y + r.h - (value - yMin) / (yMax - yMin) * r.h + offset;
                strip.append(sf::Vertex{{px, std::clamp(py, r.y, r.y + r.h)}, color});
            }
            window.draw(strip);
        }
    };

    bool paused = false;
    float phase = 0.f;  // how far the moving charges have travelled around the loop
    sf::Clock clock;
    while (window.isOpen()) {
        float dt = std::min(clock.restart().asSeconds(), 0.05f);

        // ---- events ----
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                bool changed = true;  // did R or C change? (then a new curve segment begins)
                switch (key->code) {
                    case sf::Keyboard::Key::Escape: window.close(); changed = false; break;
                    case sf::Keyboard::Key::Space:
                        circuit.setCharging(!circuit.charging);
                        changed = false;
                        break;
                    case sf::Keyboard::Key::P: paused = !paused; changed = false; break;
                    case sf::Keyboard::Key::Enter: circuit.reset(); changed = false; break;
                    case sf::Keyboard::Key::Up:    circuit.R = std::min(circuit.R + 1.f, 20.f); break;
                    case sf::Keyboard::Key::Down:  circuit.R = std::max(circuit.R - 1.f, 1.f); break;
                    case sf::Keyboard::Key::Right: circuit.C = std::min(circuit.C + 10.f, 250.f); break;
                    case sf::Keyboard::Key::Left:  circuit.C = std::max(circuit.C - 10.f, 10.f); break;
                    case sf::Keyboard::Key::Num1: circuit.R = 5.f;  circuit.C = 100.f; break;  // tau 0.5 s
                    case sf::Keyboard::Key::Num2: circuit.R = 10.f; circuit.C = 100.f; break;  // tau 1 s
                    case sf::Keyboard::Key::Num3: circuit.R = 10.f; circuit.C = 200.f; break;  // tau 2 s
                    case sf::Keyboard::Key::Num4: circuit.R = 20.f; circuit.C = 250.f; break;  // tau 5 s
                    default: changed = false; break;
                }
                if (changed)
                    circuit.startSegment();
            }
        }

        // ---- physics ----
        if (!paused) {
            circuit.update(dt);
            // charges move faster while the voltage is far from its target (large current)
            float drive = std::fabs(circuit.target() - circuit.vc) / circuit.V0;
            phase += (circuit.current() >= 0.f ? 1.f : -1.f) * 400.f * drive * dt;
        }
        const float vFraction = circuit.vc / circuit.V0;

        // ---- drawing: the circuit ----
        window.clear(bg);
        drawLine(window, {x0, y1}, {x0, y0}, 3.f, wireColor);
        drawLine(window, {x0, y0}, {x1, y0}, 3.f, wireColor);
        drawLine(window, {x1, y0}, {x1, y1}, 3.f, wireColor);
        drawLine(window, {x1, y1}, {x0, y1}, 3.f, wireColor);

        // moving charges (conventional current: clockwise while charging)
        sf::CircleShape charge(4.f);
        charge.setOrigin({4.f, 4.f});
        charge.setFillColor(sf::Color(255, 230, 80));
        const int chargeCount = 28;
        for (int k = 0; k < chargeCount; ++k) {
            charge.setPosition(pathPos(phase + static_cast<float>(k) * loopLen / chargeCount));
            window.draw(charge);
        }

        // resistor (top)
        mask({xmid, y0}, 120.f, 36.f);
        sf::RectangleShape resistor({100.f, 28.f});
        resistor.setOrigin({50.f, 14.f});
        resistor.setPosition({xmid, y0});
        resistor.setFillColor(bg);
        resistor.setOutlineColor(sf::Color::White);
        resistor.setOutlineThickness(3.f);
        window.draw(resistor);
        char line[256];
        std::snprintf(line, sizeof(line), "R = %.0f kOhm", circuit.R);
        put(line, xmid, y0 - 42.f, sf::Color::White, 17, Align::Center);

        // capacitor (right): the plates take on color as it charges
        mask({x1, ymid}, 90.f, 46.f);
        drawLine(window, {x1, ymid - 23.f}, {x1, ymid - 9.f}, 3.f, wireColor);
        drawLine(window, {x1, ymid + 9.f}, {x1, ymid + 23.f}, 3.f, wireColor);
        drawLine(window, {x1 - 35.f, ymid - 9.f}, {x1 + 35.f, ymid - 9.f}, 6.f,
                 mix(sf::Color::White, sf::Color(255, 90, 90), vFraction));
        drawLine(window, {x1 - 35.f, ymid + 9.f}, {x1 + 35.f, ymid + 9.f}, 6.f,
                 mix(sf::Color::White, sf::Color(90, 140, 255), vFraction));
        std::snprintf(line, sizeof(line), "C = %.0f uF", circuit.C);
        put(line, x1 + 55.f, ymid - 10.f, sf::Color::White, 17);
        put("+", x1 + 42.f, ymid - 26.f, sf::Color(255, 90, 90), 17);
        put("-", x1 + 42.f, ymid + 6.f, sf::Color(90, 140, 255), 17);

        // battery (left): in the circuit while charging, set aside while discharging
        if (circuit.charging) {
            mask({x0, ymid}, 90.f, 46.f);
            drawLine(window, {x0, ymid - 23.f}, {x0, ymid - 9.f}, 3.f, wireColor);
            drawLine(window, {x0, ymid + 9.f}, {x0, ymid + 23.f}, 3.f, wireColor);
            drawLine(window, {x0 - 30.f, ymid - 9.f}, {x0 + 30.f, ymid - 9.f}, 6.f, sf::Color::White);
            drawLine(window, {x0 - 15.f, ymid + 9.f}, {x0 + 15.f, ymid + 9.f}, 6.f, sf::Color::White);
            std::snprintf(line, sizeof(line), "%.0f V", circuit.V0);
            put(line, x0 - 45.f, ymid - 10.f, sf::Color::White, 17, Align::Right);
            put("+", x0 + 40.f, ymid - 26.f, sf::Color::White, 17);
        } else {
            const float bx = x0 - 0.045f * winW;
            drawLine(window, {bx - 30.f, ymid - 9.f}, {bx + 30.f, ymid - 9.f}, 6.f, sf::Color(90, 90, 105));
            drawLine(window, {bx - 15.f, ymid + 9.f}, {bx + 15.f, ymid + 9.f}, 6.f, sf::Color(90, 90, 105));
            put("battery", bx, ymid + 22.f, sf::Color(110, 110, 125), 14, Align::Center);
            put("(bypassed)", bx, ymid + 40.f, sf::Color(110, 110, 125), 14, Align::Center);
        }

        // ---- drawing: the graphs ----
        const float tMax = std::max(circuit.now, GRAPH_SECONDS);
        const float tMin = tMax - GRAPH_SECONDS;

        float maxCurrent = 0.01f;
        for (const Sample& s : circuit.history)
            maxCurrent = std::max(maxCurrent, std::fabs(s.i));
        maxCurrent *= 1.1f;

        drawFrame(voltageGraph, 3);
        drawFrame(currentGraph, 4);

        // a vertical line for every whole second
        for (int t = static_cast<int>(std::ceil(tMin)); t <= static_cast<int>(tMax); ++t) {
            float px = voltageGraph.x + (static_cast<float>(t) - tMin) / GRAPH_SECONDS * voltageGraph.w;
            drawLine(window, {px, voltageGraph.y}, {px, voltageGraph.y + voltageGraph.h}, 1.f, sf::Color(255, 255, 255, 20));
            drawLine(window, {px, currentGraph.y}, {px, currentGraph.y + currentGraph.h}, 1.f, sf::Color(255, 255, 255, 20));
            if (t % 2 == 0) {
                std::snprintf(line, sizeof(line), "%d s", t);
                put(line, px, currentGraph.y + currentGraph.h + 6.f, sf::Color(170, 170, 170), 13, Align::Center);
            }
        }

        // dashed lines at 1, 2, ... 5 time constants after the curve began
        for (int k = 1; k <= 5; ++k) {
            float tk = circuit.segStart + static_cast<float>(k) * circuit.tau();
            if (tk < tMin || tk > tMax)
                continue;
            float px = voltageGraph.x + (tk - tMin) / GRAPH_SECONDS * voltageGraph.w;
            for (float y = voltageGraph.y; y < voltageGraph.y + voltageGraph.h - 6.f; y += 12.f)
                drawLine(window, {px, y}, {px, y + 6.f}, 1.f, sf::Color(255, 255, 255, 110));
            std::snprintf(line, sizeof(line), "%d tau", k);
            put(line, px, voltageGraph.y + 4.f, sf::Color(220, 220, 220), 13, Align::Center);
        }

        drawCurve(voltageGraph, tMin, tMax, 0.f, circuit.V0, true, voltageColor);
        drawCurve(currentGraph, tMin, tMax, -maxCurrent, maxCurrent, false, currentColor);

        put("Capacitor voltage (V)", voltageGraph.x, voltageGraph.y - 28.f, voltageColor, 17);
        put("Current (mA)   [above zero: charging, below zero: discharging]", currentGraph.x,
            currentGraph.y - 28.f, currentColor, 17);
        for (int k = 0; k <= 3; ++k) {
            std::snprintf(line, sizeof(line), "%.0f", circuit.V0 * static_cast<float>(k) / 3.f);
            put(line, voltageGraph.x - 8.f,
                voltageGraph.y + voltageGraph.h * (1.f - static_cast<float>(k) / 3.f) - 9.f,
                sf::Color(170, 170, 170), 13, Align::Right);
        }
        for (int k = 0; k <= 4; ++k) {
            std::snprintf(line, sizeof(line), "%+.2f", -maxCurrent + 2.f * maxCurrent * static_cast<float>(k) / 4.f);
            put(line, currentGraph.x - 8.f,
                currentGraph.y + currentGraph.h * (1.f - static_cast<float>(k) / 4.f) - 9.f,
                sf::Color(170, 170, 170), 13, Align::Right);
        }

        // ---- drawing: the numbers ----
        std::string text = circuit.charging ? "Switch: CHARGING (battery connected)\n\n"
                                            : "Switch: DISCHARGING (battery bypassed)\n\n";
        std::snprintf(line, sizeof(line), "Time constant:  tau = R x C = %.2f s\n\n", circuit.tau());
        text += line;
        std::snprintf(line, sizeof(line), "Capacitor voltage:  %.2f V  (%.0f%% of %.0f V)\n",
                      circuit.vc, 100.f * vFraction, circuit.V0);
        text += line;
        std::snprintf(line, sizeof(line), "Current:            %.3f mA\n", circuit.current());
        text += line;
        std::snprintf(line, sizeof(line), "Energy stored:      %.2f mJ\n\n", circuit.energy() / 1000.f);
        text += line;
        text += "Charging:     V(t) = V0 * (1 - e^(-t/tau))\n"
                "Discharging:  V(t) = V0 * e^(-t/tau)\n"
                "After 1 tau the change is 63% done; after 5 tau, 99%.";
        if (paused)
            text += "\n\n[PAUSED]";
        info.setString(text);
        window.draw(info);

        window.draw(controls);
        window.display();
    }
}