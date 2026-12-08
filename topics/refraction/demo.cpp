#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

constexpr float PI = 3.14159265f;

struct Material {
    const char* name;
    float n;          // refractive index
    sf::Color color;  // background tint
};

const std::vector<Material> MATERIALS = {
    {"Air", 1.00f, sf::Color(25, 25, 40)},
    {"Water", 1.33f, sf::Color(25, 70, 130)},
    {"Glass", 1.52f, sf::Color(40, 110, 100)},
    {"Diamond", 2.42f, sf::Color(100, 90, 150)},
    // {"DunnoWhat", 2.42f, sf::Color(10, 90, 150)},

};

struct Refraction {
    bool tir;           // total internal reflection?
    float theta2;       // refracted angle in radians (same sign as theta1)
    float reflectance;  // fraction of the light that is reflected, 0..1
};

// Snell's law plus the Fresnel equations (average of both polarisations).
Refraction refract(float n1, float n2, float theta1) {
    float s = n1 * std::sin(theta1) / n2;
    if (std::fabs(s) >= 1.f) //fabs - absolute value of a float
        return {true, 0.f, 1.f};  // no solution: all light is reflected
    float theta2 = std::asin(s);
    float c1 = std::cos(theta1), c2 = std::cos(theta2);
    float rs = (n1 * c1 - n2 * c2) / (n1 * c1 + n2 * c2);
    float rp = (n1 * c2 - n2 * c1) / (n1 * c2 + n2 * c1);
    //Ordinar light is perpendicular and parallel vibrations (rs and rp)
    // so reflactance is average of their square 
    return {false, theta2, (rs * rs + rp * rp) / 2.f};  
}

// A thick line from "from" to "to" (a plain sf::VertexArray line is always 1 pixel).
void drawBeam(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to,
              float thickness, sf::Color color) {
    sf::Vector2f d = to - from; //
    sf::RectangleShape beam({std::hypot(d.x, d.y), thickness}); //rectangle's length
    beam.setOrigin({0.f, thickness / 2.f}); //sets the origin to the middle of the rectangle's left edge 
    beam.setPosition(from);
    beam.setRotation(sf::radians(std::atan2(d.y, d.x))); //the angle of the vector
    beam.setFillColor(color);
    window.draw(beam);
}

// Arc that starts on the normal and sweeps by "angle" (upper or lower half).
void drawArc(sf::RenderWindow& window, sf::Vector2f center, float radius,
             float angle, bool lowerHalf, sf::Color color) {
    sf::VertexArray arc(sf::PrimitiveType::LineStrip);
    const int steps = 32;
    for (int i = 0; i <= steps; ++i) {
        float t = angle * static_cast<float>(i) / steps;
        // direction from the center:
        sf::Vector2f dir = lowerHalf ? sf::Vector2f(std::sin(t), std::cos(t)) //for the lower half
                                     : sf::Vector2f(-std::sin(t), -std::cos(t)); //for the upper half
        arc.append(sf::Vertex{center + dir * radius, color});
    }
    window.draw(arc);
}

int main() {
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();//geting data about our desktop
    sf::RenderWindow window(desktop, "Refraction of Light", sf::State::Fullscreen); //render window
    window.setFramerateLimit(60); //fpc count

    const float winW = static_cast<float>(window.getSize().x); //window's height 
    const float winH = static_cast<float>(window.getSize().y); //window;s width
    const sf::Vector2f P(winW / 2.f, winH / 2.f);  // where the beam hits the boundary, aka center of a display
    const float beamLen = 0.4f * std::min(winW, winH); 
//  [ in a fix proccess ] 
    sf::Font font;
    if (!font.openFromFile("/usr/share/fonts/TTF/DejaVuSans.ttf"))
        return 1;

    sf::Text info(font, "", 20);
    info.setPosition({20.f, 20.f});
    sf::Text label(font, "", 26);
    sf::Text controls(font,
                      "Drag LMB: aim the light   Left/Right: fine-tune   U: upper material   "
                      "L: lower material   S: swap   Esc: menu",
                      15);
    controls.setFillColor(sf::Color(170, 170, 170));
    controls.setPosition({20.f, winH - 35.f});

    sf::RectangleShape upperBox({winW, winH / 2.f});
    sf::RectangleShape lowerBox({winW, winH / 2.f});
    lowerBox.setPosition({0.f, winH / 2.f});

    sf::CircleShape source(12.f);
    source.setOrigin({12.f, 12.f});
    source.setFillColor(sf::Color::Yellow);

    std::size_t upper = 0, lower = 1;       // indices into MATERIALS
    float theta1 = 30.f * PI / 180.f;       // signed: positive = light comes from the left
    const float maxTheta = 89.f * PI / 180.f;
    const float oneDegree = PI / 180.f;

    while (window.isOpen()) {
        // ---- events ----
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                switch (key->code) {
                    case sf::Keyboard::Key::Escape: window.close(); break;
                    case sf::Keyboard::Key::Left:   theta1 += oneDegree; break;
                    case sf::Keyboard::Key::Right:  theta1 -= oneDegree; break;
                    case sf::Keyboard::Key::U: upper = (upper + 1) % MATERIALS.size(); break;
                    case sf::Keyboard::Key::L: lower = (lower + 1) % MATERIALS.size(); break;
                    case sf::Keyboard::Key::S: std::swap(upper, lower); break;
                    default: break;
                }
            }
        }

        // ---- aiming with the mouse ----
        if (window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
            sf::Vector2i m = sf::Mouse::getPosition(window);
            float dx = static_cast<float>(m.x) - P.x;
            float dy = static_cast<float>(m.y) - P.y;
            if (dy < -10.f)  // only aim from the upper half
                theta1 = std::atan2(-dx, -dy);
        }
        theta1 = std::clamp(theta1, -maxTheta, maxTheta);

        // ---- physics ----
        const Material& m1 = MATERIALS[upper];
        const Material& m2 = MATERIALS[lower];
        const Refraction r = refract(m1.n, m2.n, theta1);

        const float s1 = std::sin(theta1), c1 = std::cos(theta1);
        const sf::Vector2f sourcePos = P + sf::Vector2f(-s1, -c1) * beamLen;
        const sf::Vector2f reflectedEnd = P + sf::Vector2f(s1, -c1) * beamLen;

        // ---- drawing ----
        upperBox.setFillColor(m1.color);
        lowerBox.setFillColor(m2.color);
        window.clear();
        window.draw(upperBox);
        window.draw(lowerBox);
        drawBeam(window, {0.f, P.y}, {winW, P.y}, 2.f, sf::Color(255, 255, 255, 200));

        sf::VertexArray normal(sf::PrimitiveType::Lines);
        for (float y = 0.f; y < winH; y += 28.f) {
            normal.append(sf::Vertex{{P.x, y}, sf::Color(255, 255, 255, 120)});
            normal.append(sf::Vertex{{P.x, y + 14.f}, sf::Color(255, 255, 255, 120)});
        }
        window.draw(normal);

        // brightness of a beam from the fraction of light it carries
        const auto alpha = [](float v) {
            return static_cast<std::uint8_t>(60.f + 195.f * std::clamp(v, 0.f, 1.f));
        };
        drawBeam(window, sourcePos, P, 4.f, sf::Color(255, 240, 80));
        drawBeam(window, P, reflectedEnd, 4.f, sf::Color(255, 240, 80, alpha(r.reflectance)));
        drawArc(window, P, 90.f, theta1, false, sf::Color::White);
        if (!r.tir) {
            const float s2 = std::sin(r.theta2), c2 = std::cos(r.theta2);
            drawBeam(window, P, P + sf::Vector2f(s2, c2) * beamLen, 4.f,
                     sf::Color(255, 240, 80, alpha(1.f - r.reflectance)));
            drawArc(window, P, 130.f, r.theta2, true, sf::Color::White);
        }
        source.setPosition(sourcePos);
        window.draw(source);

        // ---- text ----
        const float a1 = std::fabs(theta1) * 180.f / PI;
        char line[256];
        std::string text;
        std::snprintf(line, sizeof(line), "Incident angle:  %.1f deg\n", a1);
        text += line;
        if (r.tir) {
            text += "Refracted angle: none\n\nTOTAL INTERNAL REFLECTION\n";
            std::snprintf(line, sizeof(line),
                          "n1 * sin(a1) = %.3f is bigger than n2 = %.2f,\n"
                          "so no refracted ray can exist.\n",
                          m1.n * std::fabs(std::sin(theta1)), m2.n);
            text += line;
        } else {
            std::snprintf(line, sizeof(line), "Refracted angle: %.1f deg\n\n",
                          std::fabs(r.theta2) * 180.f / PI);
            text += line;
            std::snprintf(line, sizeof(line),
                          "Snell's law:\n  n1 * sin(a1) = %.3f\n  n2 * sin(a2) = %.3f\n",
                          m1.n * std::fabs(std::sin(theta1)),
                          m2.n * std::fabs(std::sin(r.theta2)));
            text += line;
        }
        if (m1.n > m2.n) {
            std::snprintf(line, sizeof(line), "\nCritical angle: %.1f deg\n",
                          std::asin(m2.n / m1.n) * 180.f / PI);
        } else {
            std::snprintf(line, sizeof(line),
                          "\nNo critical angle (light enters a\ndenser material)\n");
        }
        text += line;
        std::snprintf(line, sizeof(line), "Light reflected: %.1f%%\n", r.reflectance * 100.f);
        text += line;
        info.setString(text);
        window.draw(info);

        std::snprintf(line, sizeof(line), "%s  (n = %.2f)", m1.name, m1.n);
        label.setString(line);
        label.setPosition({winW - label.getLocalBounds().size.x - 30.f, 25.f});
        window.draw(label);
        std::snprintf(line, sizeof(line), "%s  (n = %.2f)", m2.name, m2.n);
        label.setString(line);
        label.setPosition({winW - label.getLocalBounds().size.x - 30.f, winH / 2.f + 25.f});
        window.draw(label);

        window.draw(controls);
        window.display();
    }
}