#include "Voyage.h"

#include <algorithm>
#include <limits>

namespace room3d {
namespace optics {
// The three design indices exaggerate visible dispersion at tabletop scale.
constexpr float redIndex = 1.32f, greenIndex = 1.57f, blueIndex = 1.79f;
constexpr float spectrumAngle = -57.f;
constexpr float firstRoll = -55.f, secondRoll = 64.f;
constexpr float minHit = 0.001f;
const float infinity = std::numeric_limits<float>::infinity();

Quad rectangle(Vec3 center, Vec3 normal, float halfWidth, float halfHeight) {
    const Vec3 horizontal = unit(cross({0, 1, 0}, normal));
    const Vec3 vertical = cross(normal, horizontal);
    const Vec3 width = horizontal * halfWidth;
    const Vec3 height = vertical * halfHeight;
    return {center - width - height, center + width - height,
            center + width + height, center - width + height};
}

float hitRectangle(Vec3 origin, Vec3 direction, const Quad& quad, Vec3 normal) {
    const float denominator = dot(direction, normal);
    if (std::abs(denominator) < 1e-6f) return infinity;
    const float t = dot(quad[0] - origin, normal) / denominator;
    if (t <= minHit) return infinity;

    const Vec3 offset = origin + direction * t - quad[0];
    const Vec3 across = quad[1] - quad[0];
    const Vec3 up = quad[3] - quad[0];
    const float x = dot(offset, across);
    const float y = dot(offset, up);
    if (x < 0 || x > dot(across, across) || y < 0 || y > dot(up, up)) return infinity;
    return t;
}

// Intersect the three axis intervals. For the room, use the exit interval endpoint.
float hitBox(Vec3 origin, Vec3 direction, Box box, bool exitOnly) {
    const float starts[] = {origin.x, origin.y, origin.z};
    const float dirs[] = {direction.x, direction.y, direction.z};
    const float lows[] = {box.min.x, box.min.y, box.min.z};
    const float highs[] = {box.max.x, box.max.y, box.max.z};
    float enter = -infinity;
    float leave = infinity;
    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(dirs[axis]) < 1e-6f) {
            if (starts[axis] < lows[axis] || starts[axis] > highs[axis]) return infinity;
            continue;
        }
        float a = (lows[axis] - starts[axis]) / dirs[axis];
        float b = (highs[axis] - starts[axis]) / dirs[axis];
        if (a > b) std::swap(a, b);
        enter = std::max(enter, a);
        leave = std::min(leave, b);
    }
    if (enter > leave || leave <= minHit) return infinity;
    return exitOnly || enter <= minHit ? leave : enter;
}

float hitTriangle(Vec3 origin, Vec3 dir, Vec3 a, Vec3 b, Vec3 c) {
    const Vec3 edge1 = b - a, edge2 = c - a;
    const Vec3 p = cross(dir, edge2);
    const float det = dot(edge1, p);
    if (std::abs(det) < 1e-6f) return infinity;
    const Vec3 offset = origin - a;
    const float u = dot(offset, p) / det;
    const Vec3 q = cross(offset, edge1);
    const float v = dot(dir, q) / det;
    const float t = dot(edge2, q) / det;
    return u >= -1e-5f && v >= -1e-5f && u + v <= 1.00001f && t > minHit ? t : infinity;
}

Vec3 refract(Vec3 dir, Vec3 outwardNormal, float glassIndex) {
    const bool entering = dot(dir, outwardNormal) < 0.0f;
    const Vec3 normal = entering ? outwardNormal : outwardNormal * -1.0f;
    const float ratio = entering ? 1.0f / glassIndex : glassIndex;
    const float cosine = std::clamp(-dot(dir, normal), 0.0f, 1.0f);
    const float k = 1.0f - ratio * ratio * (1.0f - cosine * cosine);
    if (k < 0.0f) return unit(dir + normal * (2.0f * cosine));
    return unit(dir * ratio + normal * (ratio * cosine - std::sqrt(k)));
}
}

using namespace optics;

Vec3 Mirror::normal() const {
    const float horizontal = std::cos(radians(pitch));
    return {horizontal * std::cos(radians(yaw)), std::sin(radians(pitch)),
            horizontal * std::sin(radians(yaw))};
}

Quad Mirror::corners(float halfWidth, float halfHeight) const {
    return rectangle(center, normal(), halfWidth, halfHeight);
}

Quad Receiver::corners(float halfExtent) const {
    return rectangle(center, normal, halfExtent, halfExtent);
}

std::array<Vec3, 6> Prism::vertices() const {
    std::array<Vec3, 6> points{{
        {-.40f,.82f,-.39f}, {.40f,.82f,-.39f}, {-.40f,-.82f,-.39f},
        {-.40f,.82f,.39f}, {.40f,.82f,.39f}, {-.40f,-.82f,.39f}
    }};
    const float c = std::cos(radians(roll)), s = std::sin(radians(roll));
    for (auto& p : points) p = center + Vec3{p.x, c*p.y - s*p.z, s*p.y + c*p.z};
    return points;
}

Room::Room(Scenario mode) : scenario(mode) {
    if (mode == Scenario::Dawn) {
        source = {-5.8f,1.55f,.25f};
        mirrors[0] = {{-1.85f,source.y,source.z}, 85.f,0};
        receivers[0].center = {2.80f,source.y,-2.9f};
        receivers[1].center = {3.90f,source.y,2.63f};
        for (auto& receiver : receivers) receiver.normal = unit(mirrors[0].center-receiver.center);
        return;
    }
    if (mode == Scenario::Core) {
        source = {-5.8f,1.65f,0};
        mirrors[0] = {{-3.25f,source.y,0}, 49.f,-11.f};
        mirrors[1] = {{1.38f,source.y,0}, 88.f,2.f};
        receivers[0].center = {-.10f,3.55f,-2.94f};
        receivers[1].center = {3.64f,2.85f,2.96f};
        for (int i=0; i<2; ++i) receivers[i].normal = unit(mirrors[i].center-receivers[i].center);
        return;
    }
    if (mode == Scenario::Refraction || spectrum()) {
        source = {-5.8f,1.65f,spectrum() ? 1.7f : 0.f};
        prism.center = {spectrum() ? -3.5f : -2.30f,source.y,source.z};
        prism.roll = spectrum() ? 14.f : 4.f;
        // At normal incidence the central ray exits at the wedge centre.
        // Place the target discs on a plane across the chamber, using Snell's law.
        const float wedge = std::atan(.8f/1.64f);
        for (int i=0; i<2; ++i) {
            const float index = spectrum() ? (i == 0 ? redIndex : blueIndex) : Prism::glassIndex;
            const float angle = radians(spectrum() ? spectrumAngle : (i == 0 ? firstRoll : secondRoll));
            const float distance = 4.7f-prism.center.x;
            const float spread = distance * std::tan(std::asin(index*std::sin(wedge))-wedge);
            const Vec3 offset{distance,spread*std::cos(angle),spread*std::sin(angle)};
            receivers[i] = {prism.center+offset,unit(offset*-1)};
        }
        return;
    }
    if (!interlock()) {
        for (auto& receiver : receivers) receiver.normal = unit(mirrors[1].center - receiver.center);
        return;
    }
    source = {-5.8f, 1.15f, 2.30f};
    mirrors[0] = {{-3.9f, source.y, source.z}, 48.0f, -8.0f};
    receivers[0] = {{4.70f, 1.15f, -1.75f}, unit(Vec3{Track::centerX, source.y, source.z} - Vec3{4.70f,1.15f,-1.75f})};
    receivers[1] = {{4.70f, 4.70f, -1.43f}, unit(prism.center - Vec3{4.70f,4.70f,-1.43f})};
    // The boxes are the solid material around one real opening, shared by rendering and ray tests.
    apertureWall = {{
        {{-.22f,0,-3.20f},{.22f,2.82f,.64f}},
        {{-.22f,0,.97f},{.22f,2.82f,3.32f}},
        {{-.22f,0,.64f},{.22f,.94f,.97f}},
        {{-.22f,1.36f,.64f},{.22f,2.82f,.97f}}
    }};
}

int Room::mirrorCount() const {
    if (scenario == Scenario::Relay || splitter()) return 2;
    return scenario == Scenario::Dawn || interlock() ? 1 : 0;
}

Band Room::filter(int index) const {
    return (index == 0) != filtersSwapped ? Band::Red : Band::Blue;
}

float Room::suggestedRoll() const {
    if (spectrum()) return spectrumAngle;
    if (interlock()) return prismHint;
    return nextTarget() == 0 ? firstRoll : secondRoll;
}

void Room::rotate(int selected, float yaw, float pitch) {
    if (isPrism(selected)) {
        prism.roll = std::remainder(prism.roll+yaw,360.f);
        return;
    }
    auto& mirror = mirrors[selected];
    mirror.yaw = std::remainder(mirror.yaw+yaw,360.f);
    if (scenario != Scenario::Dawn) mirror.pitch = std::clamp(mirror.pitch+pitch,-85.f,85.f);
    if (splitter() && selected == 0) mirrors[1].yaw = std::remainder(mirrors[1].yaw-yaw,360.f);
}

void Room::align(int selected) {
    if (isPrism(selected)) {
        prism.roll = suggestedRoll();
        return;
    }
    const auto aim = suggestedAim(selected);
    mirrors[selected].center = aim.center;
    rotate(selected,aim.yaw-mirrors[selected].yaw,aim.pitch-mirrors[selected].pitch);
}

bool Room::nearSolution(int selected) const {
    if (isPrism(selected)) return std::abs(std::remainder(prism.roll-suggestedRoll(),360.f)) < 4.f;
    const auto& mirror = mirrors[selected];
    const auto aim = suggestedAim(selected);
    return std::abs(std::remainder(aim.yaw-mirror.yaw,360.f)) < 3.f &&
           std::abs(aim.pitch-mirror.pitch) < 3.f && std::abs(aim.center.x-mirror.center.x) < .14f;
}

Room Room::solution() const {
    Room guide = *this;
    guide.filtersSwapped = false;
    for (int i=0; i<opticCount(); ++i) guide.align(i);
    guide.update();
    return guide;
}

void Room::update() {
    beam.clear();
    if (simultaneous()) for (auto& receiver : receivers) receiver.lit = false;
    trace(source,{1,0,0},0,spectrum() ? Band::White : Band::Warm);
    if (interlock()) trace(upperSource,{1,0,0},1,Band::Cool);
}

void Room::slideMirror(float distance) {
    if (interlock()) mirrors[0].center.x = std::clamp(mirrors[0].center.x + distance, Track::minX, Track::maxX);
}

void Room::trace(Vec3 origin, Vec3 direction, int channel, Band band, int step) {
    const auto prismPoints = prism.vertices();
    Vec3 interior{};
    for (const auto point : prismPoints) interior = interior + point * (1.0f / 6.0f);
    for (; step < 12; ++step) {
        float distance = hitBox(origin, direction, bounds, true);
        Surface surface = Surface::Room;
        int index = -1;
        const auto consider = [&](float candidate, Surface type, int id) {
            if (candidate < distance) {
                distance = candidate;
                surface = type;
                index = id;
            }
        };
        for (const Box& part : serviceDeck) consider(hitBox(origin,direction,part),Surface::Wall,-1);
        if (interlock()) {
            for (const Box& part : apertureWall) consider(hitBox(origin,direction,part),Surface::Wall,-1);
        } else if (hasWall()) {
            consider(hitBox(origin,direction,wall),Surface::Wall,-1);
        }
        if (hasPrism()) {
            for (int i = 0; i < 8; ++i) {
                const auto& face = Prism::triangles[i];
                consider(hitTriangle(origin, direction, prismPoints[face[0]], prismPoints[face[1]], prismPoints[face[2]]),
                         Surface::Prism, i);
            }
        }
        for (int i = 0; i < mirrorCount(); ++i) {
            const auto& mirror = mirrors[i];
            consider(hitRectangle(origin, direction, mirror.corners(), mirror.normal()), Surface::Mirror, i);
        }
        for (int i = 0; i < static_cast<int>(receivers.size()); ++i) {
            const auto& receiver = receivers[i];
            consider(hitRectangle(origin, direction, receiver.corners(), receiver.normal), Surface::Receiver, i);
        }
        if (!std::isfinite(distance)) break;
        const Vec3 hit = origin + direction * distance;
        beam.push_back({origin, hit, surface, index, channel, band});
        const bool relayed = scenario!=Scenario::Relay ||
            (beam.size()>=3 && beam[0].endSurface==Surface::Mirror && beam[0].index==0 &&
             beam[1].endSurface==Surface::Mirror && beam[1].index==1);
        if (surface == Surface::Receiver && relayed && (!interlock() || channel == index) &&
            (!splitter() || (channel == index && step >= (channel == 0 ? 1 : 2))) &&
            (!spectrum() || filter(index) == band) &&
            dot(direction, receivers[index].normal) < 0.0f) {
            receivers[index].lit = true;
        }
        if (surface == Surface::Prism) {
            const auto& face = Prism::triangles[index];
            const Vec3 a = prismPoints[face[0]], b = prismPoints[face[1]], c = prismPoints[face[2]];
            Vec3 outward = unit(cross(b-a, c-a));
            if (dot(outward, a - interior) < 0) outward = outward * -1;
            if (band == Band::White && dot(direction,outward) > 0) {
                trace(hit,refract(direction,outward,redIndex),0,Band::Red,step+1);
                trace(hit,refract(direction,outward,greenIndex),1,Band::Green,step+1);
                trace(hit,refract(direction,outward,blueIndex),2,Band::Blue,step+1);
                return;
            }
            direction = refract(direction,outward,Prism::glassIndex);
        } else if (surface == Surface::Mirror) {
            if (splitter() && index == 0 && step == 0) {
                // One transmitted branch, then keep tracing the reflected one here.
                trace(hit,direction,1,band,step+1);
            }
            const Vec3 normal = mirrors[index].normal();
            direction = unit(direction - normal * (2.0f * dot(direction, normal)));
        } else break;
        origin = hit;
    }
}

int Room::progress() const {
    return static_cast<int>(std::count_if(receivers.begin(), receivers.end(),
                                          [](const Receiver& receiver) { return receiver.lit; }));
}

Mirror Room::suggestedAim(int selectedMirror) const {
    if (interlock()) {
        const Vec3 center{Track::centerX, source.y, source.z};
        const Vec3 normal = unit(Vec3{1,0,0} - unit(receivers[0].center - center));
        return {center, degrees(std::atan2(normal.z,normal.x)), 0};
    }
    if (scenario == Scenario::Dawn || splitter()) {
        const auto center = mirrors[selectedMirror].center;
        const auto target = receivers[splitter() ? selectedMirror : nextTarget()].center;
        Vec3 normal = unit(Vec3{1,0,0}-unit(target-center));
        if (scenario==Scenario::Dawn && normal.z<0) normal=normal*-1.f;
        return {center, degrees(std::atan2(normal.z,normal.x)), degrees(std::asin(normal.y))};
    }
    const auto next = std::find_if(receivers.begin(), receivers.end(),
                                   [](const Receiver& receiver) { return !receiver.lit; });
    const auto& receiver = next == receivers.end() ? receivers.back() : *next;
    const Vec3 relayDirection = unit(mirrors[1].center - mirrors[0].center);
    const Vec3 incoming = selectedMirror == 0 ? Vec3{1, 0, 0} : relayDirection;
    const Vec3 outgoing = selectedMirror == 0 ? relayDirection : unit(receiver.center - mirrors[1].center);
    Vec3 normal = unit(incoming - outgoing);
    if (dot(normal,mirrors[selectedMirror].normal())<0) normal=normal*-1.f;
    return {mirrors[selectedMirror].center, degrees(std::atan2(normal.z, normal.x)),
            degrees(std::asin(std::clamp(normal.y, -1.0f, 1.0f)))};
}
}
