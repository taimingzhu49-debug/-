#pragma once

#include "Campaign.h"
#include "Voyage.h"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <filesystem>
#include "GpuScene.h"
#include <memory>
#include <string>
#include <vector>

namespace room3d {
constexpr int sceneLeft = 24;
constexpr int sceneWidth = 812;
constexpr int sceneHeight = 502;
constexpr int sceneTop = 106;
constexpr int windowWidth = 1200;
constexpr int windowHeight = 680;
inline const sf::IntRect sceneBounds{sceneLeft, sceneTop, sceneWidth, sceneHeight};
inline const sf::IntRect chaptersButton{24,23,99,42};
inline const sf::IntRect soundButton{866,25,94,36};
inline const sf::IntRect hintButton{972,25,96,36};
inline const sf::IntRect resetButton{1080,25,96,36};
inline const sf::IntRect cameraButton{721,121,99,32};
inline const sf::IntRect inspectButton{607,121,104,32};
inline const std::array<sf::IntRect,2> mirrorButtons{{{876,332,135,36},{1021,332,135,36}}};
inline const sf::IntRect enterButton{68,473,229,46};
inline const sf::IntRect selectButton{68,531,229,40};
inline const sf::IntRect voyageButton{68,407,229,52};
inline const sf::IntRect modeSwitch{908,20,137,37}, voyageHelp{1055,20,125,37};
inline const sf::IntRect homeVoyage{20,20,108,37}, restartZone{1036,585,138,38};
inline const sf::IntRect autoAim{873,585,148,38}, againVoyage{477,416,246,45};
inline sf::IntRect roomTab(int k) {return {327+k*180,20,168,37};}
inline sf::IntRect opticTab(int i) {return {876+i*155,528,142,39};}
inline const sf::IntRect menuSound{68,582,110,34};
inline const sf::IntRect slideLeft{1044,449,49,31};
inline const sf::IntRect slideRight{1105,449,49,31};
inline const sf::IntRect swapButton{876,448,280,33};
inline const sf::IntRect alignButton{876,550,280,38};
inline const sf::IntRect nextButton{876,354,280,44};
inline const sf::IntRect replayButton{876,413,134,38};
inline const sf::IntRect reviewButton{1021,413,135,38};
inline const sf::IntRect endingButton{68,528,231,48};
inline const sf::IntRect backButton{58,36,106,39};
inline sf::IntRect chapterRect(int i) {
    return {58+(i%3)*368,117+(i/3)*255,348,232};
}

inline sf::View fittedView(sf::Vector2u size) {
    sf::View view(sf::FloatRect(0, 0, windowWidth, windowHeight));
    if (!size.x || !size.y) return view;
    const float scale = std::min(float(size.x) / windowWidth, float(size.y) / windowHeight);
    const float w = windowWidth * scale / size.x;
    const float h = windowHeight * scale / size.y;
    view.setViewport({(1.0f - w) * .5f, (1.0f - h) * .5f, w, h});
    return view;
}

enum class CameraFocus { Overview, Optic, Emitter };

struct Camera {
    float azimuth = 58.0f;
    float elevation = 29.0f;
    float radius = 17.5f;
    CameraFocus focus = CameraFocus::Overview;
};

inline Camera defaultCamera(const Room& room) {
    switch (room.scenario) {
        case Scenario::Dawn: return {101,44,16.7f};
        case Scenario::Relay: return {116,39,18.8f};
        case Scenario::Refraction: return {109,30,17.7f};
        case Scenario::Interlock: return {113,40,18.7f};
        case Scenario::Spectrum: return {76,29,17.4f};
        case Scenario::Core: return {107,35,18.2f};
    }
    return {};
}

struct ViewArt {
    sf::Image cover, deck;
};

ViewArt readViewArt(const std::filesystem::path& directory);

// Shared camera and model generation. A null output selects software rendering.
class SceneRaster {
    friend class View;
    using Projected = ScreenPoint;
    GpuScene* output = nullptr;
    bool hidden(Projected p,float tolerance) const;
    int rasterWidth = 960;
    int rasterHeight = 594;
    std::vector<sf::Uint8> backdrop;
    int skyStage = -1;
    void drawSky(int stage);
    void drawDial(Vec3 center, float radius, sf::Color color, int divisions);
    void flare(Vec3 center, sf::Color color, float size);
    std::vector<sf::Uint8> pixels;
    std::vector<float> depth;
    std::shared_ptr<const sf::Image> deckArt;
    void resizeBuffers(int width, int height);
    Vec3 eye, forward, right, up;
    float zoom = 0.0f;
    float gateMotion = 0.0f;
    Projected project(Vec3 point) const;
    void pixel(int x, int y, float inverseDepth, sf::Color color, bool writeDepth);
    void triangle(Vec3 a, Vec3 b, Vec3 c, sf::Color color, bool deckTexture = false,
                  bool writeDepth = true, const sf::Color* cornerColors = nullptr);
    void quad(const Quad& face, sf::Color color, bool deckTexture = false, bool writeDepth = true);
    void gradient(const Quad& face, const std::array<sf::Color,4>& colors, bool writeDepth = true);
    void line(Vec3 a, Vec3 b, sf::Color color, int radius = 0);
    void box(Box bounds, sf::Color color, bool edges = false, float yaw = 0.0f, Vec3 pivot = {});
    void enclosure(Vec3 center, Vec3 halfSize, float bevel, sf::Color color);
    void tube(Vec3 center, Vec3 axis, float length, float radius, sf::Color color,
              float tipRadius, float bore = 0.0f, bool polished = false);
    void opticalFrame(const Quad& aperture, Vec3 normal, sf::Color shell, sf::Color trim);
    void drawFacility(const Room& room);
    void drawEmitter(Vec3 source, sf::Color signal, bool elevated);
    void drawGimbal(const Mirror& mirror, bool selected, bool onTrack, bool splitter);
    void renderRoom(const Room& room, const Camera& camera, int selected, bool guide = false);
    void drawGuide(const Room& room, int selected);
    void lightPool(Vec3 position, sf::Color color, float size);
    void drawBeam(const std::vector<Segment>& rays);
    bool clipFront(Vec3& a,Vec3& b) const;
    void station(const Voyage& v);
};

class View : private SceneRaster {
public:
    View();
    void drawVoyage(sf::RenderTarget&, const Voyage&, sf::Vector2i, float);
    int pickVoyage(const Voyage&,sf::Vector2f) const;
    sf::Vector2u sceneSize() const { return output ? output->image().getSize() : texture.getSize(); }
    unsigned samples() const { return output ? output->samples() : 0; }
    bool ready() const { return textureReady; }
    void loadArt(const std::filesystem::path& directory);
    void applyArt(ViewArt art);
    void drawMenu(sf::RenderTarget& target, const Session& session, sf::Vector2i mouse);
    void drawChapters(sf::RenderTarget& target, const Session& session, sf::Vector2i mouse, int focus);
    void drawEnding(sf::RenderTarget& target, const Session& session, sf::Vector2i mouse, float seconds);
    int pick(const Room& room, sf::Vector2f mouse) const;
    void resetAnimation();
    void draw(sf::RenderTarget& target, const Room& room, const Camera& camera, const Session& session,
              float seconds = 0.0f, sf::Vector2i mouse = {-1,-1});

private:
    GpuScene gpu;
    bool stationCached=false;
    Voyage previousStation;
    sf::Vector2i canvas{};
    void fitCanvas(sf::RenderTarget& target,bool wide=false);
    sf::Texture texture;
    sf::Texture coverArt;
    std::array<sf::Texture, campaign.size()> previews;
    int previewsReady = 0;
    sf::Clock animation;
    sf::Font font;
    bool textureReady = false;
    bool fontReady = false;
    sf::Vector2i pointer;
    void cover(sf::RenderTarget& target, int opacity);
    void button(sf::RenderTarget& target, sf::IntRect bounds, const std::string& name,
                bool primary = false, bool selected = false);
    float beamTravel = 0.0f;

    bool configureRaster(int width, int height);
    void drawPulses(sf::RenderTarget& target, const std::vector<Segment>& rays,bool wide=false);
    void preparePreview();
    Camera lastCamera;
    std::array<Mirror,2> lastMirrors{};
    Scenario lastScenario = Scenario::Dawn;
    int lastSelection = -1;
    int lastProgress = -1;
    float lastRoll = 0;
    bool lastFilter = false, lastGuide = false;
    void label(sf::RenderTarget& target, Vec3 point, Vec3 anchor, const char* text, sf::Color color);
    void text(sf::RenderTarget& target, const std::string& content, float x, float y,
              unsigned size, sf::Color color, bool bold = false);
    void centeredText(sf::RenderTarget& target, const std::string& content, sf::FloatRect rect,
                      unsigned size, sf::Color color, bool bold = false);
};
}
