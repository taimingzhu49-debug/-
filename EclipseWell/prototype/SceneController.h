#ifndef SCENECONTROLLER_H
#define SCENECONTROLLER_H
#include "RaySolver.h"
#include "Vec2.h"
#include <SFML/Window.hpp>
#include <array>
#include <optional>

inline constexpr std::array<LightColor, 3> kSpectrum{
    LightColor::Red, LightColor::Green, LightColor::Blue
};

struct SceneState {
    int level = 1;
    Vec2 lightSource;
    std::vector<OpticalElement> elements;
    int selectedId = -1;
    bool doorOpen = false;
    RayResult lastRay;
    std::array<RayResult, kSpectrum.size()> spectrumRays;
    std::vector<int> activatedReceiverIds;

    bool isReceiverActivated(int id) const;
};

class SceneController {
public:
    SceneState state;

    void initLevel(int level = 1);
    Vec2 screenToWorld(sf::Vector2i screenPos);
    int pickElement(Vec2 worldPt);
    void dragElement(OpticalElement& elem, Vec2 worldPt);
    void updateFrame();
    void handleMouseEvent(const sf::Event& event, sf::Vector2i mousePos);
private:
    RaySolver solver;
    std::optional<float> previousMouseAngle;
    Vec2 prismDragOffset;
};
#endif
