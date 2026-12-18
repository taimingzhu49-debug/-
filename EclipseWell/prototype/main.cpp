#include <SFML/Graphics.hpp>
#include <string>
#include "SceneController.h"
#include "Renderer.h"

int main() {
    sf::RenderWindow window(sf::VideoMode(kRoomWidth, kWindowHeight), "Light Room",
                            sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    sf::View roomView(sf::FloatRect(0.0f, 0.0f, kRoomWidth, kRoomHeight));
    roomView.setViewport({0.0f, static_cast<float>(kHeaderHeight) / kWindowHeight,
                          1.0f, static_cast<float>(kRoomHeight) / kWindowHeight});
    SceneController scene;
    Renderer renderer;
    sf::Clock frameClock;
    const auto loadLevel = [&](int number) {
        scene.initLevel(number);
        renderer.resetDoorAnimation();
        const char* const levelNames[] = {
            u8"镜面反射 · 旋转镜子",
            u8"棱镜折射 · 移动棱镜",
            u8"色散分光 · 让三色光命中同色接收器"
        };
        const std::string title = std::string(u8"光线密室 · ") + levelNames[number - 1]
                                + u8" · 1/2/3 切换 · R 重置";
        window.setTitle(sf::String::fromUtf8(title.begin(), title.end()));
    };
    loadLevel(1);

    while (window.isOpen()) {
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) {
                window.close();
                break;
            }
            if (e.type == sf::Event::KeyPressed) {
                if (e.key.code == sf::Keyboard::Num1 || e.key.code == sf::Keyboard::Numpad1) loadLevel(1);
                else if (e.key.code == sf::Keyboard::Num2 || e.key.code == sf::Keyboard::Numpad2) loadLevel(2);
                else if (e.key.code == sf::Keyboard::Num3 || e.key.code == sf::Keyboard::Numpad3) loadLevel(3);
                else if (e.key.code == sf::Keyboard::R) loadLevel(scene.state.level);
            } else if (e.type == sf::Event::MouseButtonPressed || e.type == sf::Event::MouseButtonReleased) {
                const sf::Vector2i pixel(e.mouseButton.x, e.mouseButton.y);
                if (e.type == sf::Event::MouseButtonReleased || window.getViewport(roomView).contains(pixel)) {
                    const auto point = window.mapPixelToCoords(pixel, roomView);
                    scene.handleMouseEvent(e, {static_cast<int>(point.x), static_cast<int>(point.y)});
                }
            } else if (e.type == sf::Event::MouseMoved) {
                const auto point = window.mapPixelToCoords({e.mouseMove.x, e.mouseMove.y}, roomView);
                scene.handleMouseEvent(e, {static_cast<int>(point.x), static_cast<int>(point.y)});
            } else if (e.type == sf::Event::LostFocus) {
                scene.handleMouseEvent(e, {});
            }
        }
        if (!window.isOpen()) break;
        scene.updateFrame();
        window.setView(roomView);
        renderer.draw(window, scene.state, frameClock.restart().asSeconds());
        window.display();
    }
    return 0;
}
