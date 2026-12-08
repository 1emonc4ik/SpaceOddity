#include <SFML/Graphics.hpp> //2D engine
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

// ---- layout (pixels). Panel size is computed from the real window size in main(). ----
constexpr float LIST_X = 20.f, LIST_Y = 90.f, LIST_W = 280.f, ROW_H = 44.f;
constexpr float PANEL_X = 340.f, PANEL_Y = 80.f;
constexpr unsigned int BODY_SIZE = 18, ITEM_SIZE = 22;

struct Topic {
    std::string name;   // folder name
    std::string title;  // shown in the menu
    fs::path folder;
    std::string text;   // explanation, already word-wrapped
};

// The project root is the folder that contains launcher/ and topics/.
// Found from the launcher's own location, so it works from any current directory.
fs::path projectRoot() {
    std::error_code ec;
    fs::path exe = fs::read_symlink("/proc/self/exe", ec);  // Linux only
    if (ec)
        return fs::current_path();
    return exe.parent_path().parent_path();  // .../launcher/launcher -> project root
}

std::string readFile(const fs::path& path) {
    std::ifstream file(path);
    if (!file)
        return "(no explanation.txt in this folder)";
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

// "coupled_pendulums" -> "Coupled pendulums"
std::string prettyName(std::string name) {
    std::replace(name.begin(), name.end(), '_', ' ');
    if (!name.empty())
        name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
    return name;
}

// Breaks text into lines no wider than maxWidth pixels (blank lines are kept).
std::string wrapText(const std::string& text, const sf::Font& font,
                     unsigned int size, float maxWidth) {
    sf::Text probe(font, "", size);
    std::istringstream lines(text);
    std::string line, result;
    while (std::getline(lines, line)) {
        std::istringstream words(line);
        std::string word, current;
        while (words >> word) {
            std::string candidate = current.empty() ? word : current + " " + word;
            probe.setString(candidate);
            if (probe.getLocalBounds().size.x > maxWidth && !current.empty()) {
                result += current + "\n";
                current = word;
            } else {
                current = candidate;
            }
        }
        result += current + "\n";
    }
    return result;
}

std::vector<Topic> loadTopics(const fs::path& root, const sf::Font& font, float wrapWidth) {
    std::vector<Topic> topics;
    if (!fs::exists(root))
        return topics;
    for (const auto& entry : fs::directory_iterator(root)) {
        if (!entry.is_directory())
            continue;
        std::string name = entry.path().filename().string();
        std::string raw = readFile(entry.path() / "explanation.txt");
        topics.push_back({name, prettyName(name), entry.path(),
                          wrapText(raw, font, BODY_SIZE, wrapWidth)});
    }
    std::sort(topics.begin(), topics.end(),
              [](const Topic& a, const Topic& b) { return a.name < b.name; });
    return topics;
}

// Runs the topic's demo. Returns an error message, or "" if all went well.
std::string launchDemo(const Topic& topic, sf::RenderWindow& window) {
    if (!fs::exists(topic.folder / "demo"))
        return "No built 'demo' in " + topic.folder.string() + " - run ./build.sh first.";

    std::string cmd = "cd \"" + topic.folder.string() + "\" && ./demo";
    window.setVisible(false);
    int rc = std::system(cmd.c_str());
    window.setVisible(true);

    if (rc != 0)
        return "The demo exited with an error (code " + std::to_string(rc) + ").";
    return "";
}

int main() {
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    sf::RenderWindow window(desktop, "Physics Demo Hub", sf::State::Fullscreen);
    window.setFramerateLimit(60);

    // Everything below is laid out from the REAL window size.
    const float winW = static_cast<float>(window.getSize().x);
    const float winH = static_cast<float>(window.getSize().y);
    const float panelW = winW - PANEL_X - 40.f;
    const float panelH = winH - PANEL_Y - 100.f;

    sf::Font font;
    if (!font.openFromFile("/usr/share/fonts/TTF/DejaVuSans.ttf"))
        return 1;

    std::vector<Topic> topics = loadTopics(projectRoot() / "topics", font, panelW - 10.f);
    std::size_t selected = 0;
    float scroll = 0.f;
    std::string status;

    sf::Text title(font, "Physics Demo Hub", 32);
    title.setPosition({LIST_X, 20.f});

    sf::Text hint(font,
                  "[Up/Down/click] choose   [Enter] start   [PgUp/PgDn/wheel] scroll   "
                  "[F5] reload   [Esc] quit",
                  14);
    hint.setFillColor(sf::Color(150, 150, 150));
    hint.setPosition({(winW - hint.getLocalBounds().size.x) / 2.f, winH - 35.f});

    sf::Text statusText(font, "", 16);
    statusText.setPosition({LIST_X, winH - 70.f});
    statusText.setFillColor(sf::Color(255, 90, 90));

    sf::Text item(font, "", ITEM_SIZE);
    sf::Text body(font, "", BODY_SIZE);
    body.setPosition({PANEL_X, PANEL_Y});

    sf::RectangleShape highlight({LIST_W, ROW_H - 6.f});
    highlight.setFillColor(sf::Color(60, 60, 95));

    // A view that only shows the explanation panel, so scrolled text gets clipped.
    sf::View panel(sf::FloatRect({PANEL_X, PANEL_Y}, {panelW, panelH}));
    panel.setViewport(sf::FloatRect({PANEL_X / winW, PANEL_Y / winH},
                                    {panelW / winW, panelH / winH}));

    auto select = [&](std::size_t i) {
        selected = i;
        scroll = 0.f;
        status.clear();
    };

    while (window.isOpen()) {
        // ---- events ----
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();

            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape)
                    window.close();
                if (key->code == sf::Keyboard::Key::PageDown)
                    scroll += panelH * 0.8f;
                if (key->code == sf::Keyboard::Key::PageUp)
                    scroll -= panelH * 0.8f;
                if (key->code == sf::Keyboard::Key::F5) {
                    topics = loadTopics(projectRoot() / "topics", font, panelW - 10.f);
                    select(topics.empty() ? 0 : std::min(selected, topics.size() - 1));
                }
                if (!topics.empty()) {
                    if (key->code == sf::Keyboard::Key::Up && selected > 0)
                        select(selected - 1);
                    if (key->code == sf::Keyboard::Key::Down && selected + 1 < topics.size())
                        select(selected + 1);
                    if (key->code == sf::Keyboard::Key::Enter)
                        status = launchDemo(topics[selected], window);
                }
            }

            if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>())
                scroll -= wheel->delta * 40.f;

            if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (click->button == sf::Mouse::Button::Left &&
                    click->position.x >= LIST_X && click->position.x <= LIST_X + LIST_W &&
                    click->position.y >= LIST_Y) {
                    std::size_t row =
                        static_cast<std::size_t>((click->position.y - LIST_Y) / ROW_H);
                    if (row < topics.size())
                        select(row);
                }
            }
        }

        // ---- drawing ----
        window.clear(sf::Color(25, 25, 35));
        window.draw(title);

        if (topics.empty()) {
            body.setString("No topics found.\n\nMake sure the topics/ folder (next to "
                           "launcher/) has one subfolder per topic.");
        } else {
            for (std::size_t i = 0; i < topics.size(); ++i) {
                float y = LIST_Y + ROW_H * static_cast<float>(i);
                if (i == selected) {
                    highlight.setPosition({LIST_X, y});
                    window.draw(highlight);
                }
                item.setString(topics[i].title);
                item.setPosition({LIST_X + 10.f, y});
                item.setFillColor(i == selected ? sf::Color::Yellow : sf::Color::White);
                window.draw(item);
            }
            body.setString(topics[selected].text);
        }

        // keep scrolling inside the text
        float textHeight = body.getLocalBounds().position.y + body.getLocalBounds().size.y;
        float maxScroll = std::max(0.f, textHeight - panelH + 10.f);
        scroll = std::clamp(scroll, 0.f, maxScroll);

        panel.setCenter({PANEL_X + panelW / 2.f, PANEL_Y + panelH / 2.f + scroll});
        window.setView(panel);
        window.draw(body);
        window.setView(window.getDefaultView());

        statusText.setString(status);
        window.draw(statusText);
        window.draw(hint);
        window.display();
    }
}
