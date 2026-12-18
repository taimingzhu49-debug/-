#pragma once

#include "Room.h"
#include <SFML/Graphics.hpp>
#include <vector>

namespace room3d {
struct ScreenPoint { float x, y, inverseDepth; };

// Keep the SFML window and UI independent of the multisampled 3D framebuffer.
// Vertices use the same screen projection as mouse picking and CPU thumbnails.
class GpuScene {
public:
    bool resize(unsigned width, unsigned height);
    void setDeck(const sf::Image& image);
    void begin(const sf::Uint8* sky, bool changed);
    void face(ScreenPoint a, ScreenPoint b, ScreenPoint c, sf::Color base,
              const sf::Color* corners, bool writeDepth, bool textured, Vec3 p, Vec3 q, Vec3 r);
    void stroke(ScreenPoint a, ScreenPoint b, float width, sf::Color color);
    void beam(ScreenPoint a, ScreenPoint b, float scale, sf::Color tint, bool spectral);
    void glow(ScreenPoint center, float radius, sf::Color color);
    bool occluded(ScreenPoint p, float tolerance) const;
    void finish();
    const sf::Texture& image() const { return frame.getTexture(); }
    unsigned samples() const { return antialiasing; }
private:
    struct Vertex {
        ScreenPoint p;
        sf::Color color;
        float s=0, t=0, q=1;
    };
    using Batch = std::vector<Vertex>;
    static void quad(Batch& batch, Vertex a, Vertex b, Vertex c, Vertex d);
    static void submit(const Batch& batch);
    sf::RenderTexture frame;
    sf::Texture background, deck;
    sf::Shader floorShader;
    Batch solid, tiles, overlay, light;
    unsigned antialiasing=0;
    bool compiled=false, hasDeck=false;
};
}
