#pragma once

#include <array>
#include <cmath>
#include <vector>

namespace room3d {
constexpr float pi = 3.14159265358979323846f;
inline float radians(float degrees) { return degrees * pi / 180.0f; }
inline float degrees(float radians) { return radians * 180.0f / pi; }

struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(Vec3 b) const { return {x + b.x, y + b.y, z + b.z}; }
    Vec3 operator-(Vec3 b) const { return {x - b.x, y - b.y, z - b.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
};

inline float dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x};
}
inline Vec3 unit(Vec3 v) {
    const float length = std::sqrt(dot(v, v));
    return length > 1e-6f ? v * (1.0f / length) : Vec3{};
}

struct Box { Vec3 min, max; };
using Quad = std::array<Vec3, 4>;

struct Mirror {
    Vec3 center;
    float yaw, pitch;
    Vec3 normal() const;
    Quad corners(float halfWidth = 0.72f, float halfHeight = 0.56f) const;
};

struct Receiver {
    Vec3 center;
    Vec3 normal;
    bool lit = false;
    Quad corners(float halfExtent = 0.40f) const;
};

enum class Scenario { Dawn, Relay, Refraction, Interlock, Spectrum, Core };
inline constexpr std::array<Scenario,6> campaign{
    Scenario::Dawn, Scenario::Relay, Scenario::Refraction,
    Scenario::Interlock, Scenario::Spectrum, Scenario::Core
};
enum class Band { Warm, Cool, White, Red, Green, Blue };
enum class Surface { Room, Wall, Mirror, Prism, Receiver };
struct Segment {
    Vec3 start, end;
    Surface endSurface;
    int index;
    int channel;
    Band band = Band::Warm;
};

struct Prism {
    static constexpr float glassIndex = 1.49f;
    inline static constexpr int triangles[8][3] = {
        {0,1,2}, {3,5,4}, {0,3,4}, {0,4,1}, {1,4,5}, {1,5,2}, {2,5,3}, {2,3,0}
    };
    inline static constexpr int edges[9][2] = {
        {0,1},{1,2},{2,0},{3,4},{4,5},{5,3},{0,3},{1,4},{2,5}
    };
    Vec3 center{-1.10f, 3.35f, -2.15f};
    float roll = -38.0f;
    std::array<Vec3, 6> vertices() const;
};

struct Track {
    static constexpr float minX = -4.1f;
    static constexpr float maxX = -1.4f;
    static constexpr float centerX = -2.8f;
};

// Solid walkways used by both the optics and the scene. The steps lead
// from the laboratory floor to a service aisle behind the partition.
inline constexpr std::array<Box, 7> serviceDeck{{
    {{-6.30f,0.00f,-4.55f},{6.30f,.54f,-3.64f}},
    {{-5.32f,0.00f,-3.64f},{-4.28f,.405f,-3.39f}},
    {{-5.32f,0.00f,-3.39f},{-4.28f,.270f,-3.14f}},
    {{-5.32f,0.00f,-3.14f},{-4.28f,.135f,-2.89f}},
    {{3.50f,0.00f,-3.64f},{4.54f,.405f,-3.39f}},
    {{3.50f,0.00f,-3.39f},{4.54f,.270f,-3.14f}},
    {{3.50f,0.00f,-3.14f},{4.54f,.135f,-2.89f}}
}};

struct Room {
    Scenario scenario;
    Vec3 source{-5.8f, 1.4f, 2.4f};
    Vec3 upperSource{-5.8f, 3.35f, -2.15f};
    Box bounds{{-6.5f, 0.0f, -4.6f}, {6.5f, 5.4f, 4.6f}};
    Box wall{{-0.30f, 0.0f, 0.24f}, {0.42f, 3.75f, 2.63f}};
    std::array<Mirror, 2> mirrors{{
        {{-2.7f, 1.4f, 2.4f}, 84.0f, -11.0f},
        {{1.4f, 3.05f, -1.6f}, -100.0f, 27.0f}
    }};
    std::array<Receiver, 2> receivers{{
        {{4.7f, 4.1f, 1.35f}, {}},
        {{4.7f, 1.1f, -2.9f}, {}}
    }};
    std::vector<Segment> beam;
    Prism prism;
    std::array<Box, 4> apertureWall{};
    explicit Room(Scenario mode = Scenario::Relay);
    bool interlock() const { return scenario == Scenario::Interlock; }
    bool spectrum() const { return scenario == Scenario::Spectrum; }
    bool splitter() const { return scenario == Scenario::Core; }
    bool hasPrism() const { return interlock() || spectrum() || scenario == Scenario::Refraction; }
    bool hasWall() const { return interlock() || scenario == Scenario::Relay; }
    bool simultaneous() const { return interlock() || spectrum() || splitter(); }
    int mirrorCount() const;
    int opticCount() const { return mirrorCount() + int(hasPrism()); }
    bool isPrism(int i) const { return hasPrism() && i == mirrorCount(); }
    Vec3 opticCenter(int i) const { return isPrism(i) ? prism.center : mirrors[i].center; }
    bool filtersSwapped = true;
    Band filter(int index) const;
    int nextTarget() const { return receivers[0].lit ? 1 : 0; }
    float suggestedRoll() const;
    void rotate(int selected, float yaw, float pitch);
    void align(int selected);
    bool nearSolution(int selected) const;
    Room solution() const;
    void slideMirror(float distance);
    void update();
    int progress() const;
    Mirror suggestedAim(int selectedMirror) const;
    static constexpr float prismHint = 28.0f;
private:
    void trace(Vec3 origin, Vec3 direction, int channel, Band band, int step = 0);
};
}
