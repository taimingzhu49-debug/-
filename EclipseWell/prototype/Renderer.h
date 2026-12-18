#ifndef RENDERER_H
#define RENDERER_H
#include "SceneController.h"
#include <SFML/Graphics.hpp>

inline constexpr int kRoomWidth = 800;
inline constexpr int kRoomHeight = 500;
inline constexpr int kHeaderHeight = 88;
inline constexpr int kFooterHeight = 42;
inline constexpr int kWindowHeight = kHeaderHeight + kRoomHeight + kFooterHeight;

class Renderer {
public:
    Renderer();
    void resetDoorAnimation();
    void draw(sf::RenderTarget& win, const SceneState& state, float deltaSeconds);
private:
    sf::Font hudFont;
    bool fontReady = false;
    bool chinese = false;
    float doorProgress = 0.0f;

    void clearBackground(sf::RenderTarget& win);
    void drawElement(sf::RenderTarget& win, const OpticalElement& elem, bool receiverLit, bool selected);
    void drawLightPath(sf::RenderTarget& win, const std::vector<Vec2>& path, sf::Color color);
    void drawDoor(sf::RenderTarget& win, const SceneState& state);
    void drawHud(sf::RenderTarget& win, const SceneState& state);
};
#endif
