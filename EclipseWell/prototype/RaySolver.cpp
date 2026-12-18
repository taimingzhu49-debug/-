#include "RaySolver.h"
#include <algorithm>

namespace {
constexpr float kMinHitT = 0.001f;
// 800×500 房间的对角线不到 1000，未命中的光线会延伸到画面之外。
constexpr float kEscapingRayLength = 1000.0f;
constexpr float kDegreesToRadians = 3.14159265f / 180.0f;
constexpr float kAirIndex = 1.0f;
constexpr float kGlassIndex = 1.5f;

float glassIndex(LightColor color) {
    // 为了在小窗口里看清分光，放大不同颜色之间的折射率差异。
    switch (color) {
        case LightColor::Red: return 1.44f;
        case LightColor::Green: return 1.52f;
        case LightColor::Blue: return 1.60f;
        case LightColor::Neutral: return kGlassIndex;
    }
    return kGlassIndex;
}

float cross(Vec2 a, Vec2 b) {
    return a.x * b.y - a.y * b.x;
}
}

MirrorSegment mirrorSegment(const OpticalElement& mirror) {
    const float radians = mirror.angle * kDegreesToRadians;
    const Vec2 halfLength = Vec2(std::cos(radians), std::sin(radians)) * (mirror.w * 0.5f);
    return {mirror.pos - halfLength, mirror.pos + halfLength};
}

ReceiverBounds receiverBounds(const OpticalElement& receiver) {
    const Vec2 halfSize(receiver.w * 0.5f, receiver.h * 0.5f);
    return {receiver.pos - halfSize, receiver.pos + halfSize};
}

std::array<Vec2, 3> prismVertices(const OpticalElement& prism) {
    const float halfWidth = prism.w * 0.5f;
    const float halfHeight = prism.h * 0.5f;
    // 顶点按固定顺序排列，边的右侧法线指向棱镜外部。
    std::array<Vec2, 3> vertices{{
        {-halfWidth, -halfHeight}, {halfWidth, -halfHeight}, {-halfWidth, halfHeight}
    }};
    const float radians = prism.angle * kDegreesToRadians;
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    for (auto& point : vertices) {
        point = prism.pos + Vec2(c * point.x - s * point.y, s * point.x + c * point.y);
    }
    return vertices;
}

bool prismContains(const OpticalElement& prism, Vec2 point) {
    const auto vertices = prismVertices(prism);
    for (std::size_t i = 0; i < vertices.size(); ++i) {
        const Vec2 start = vertices[i];
        const Vec2 edge = vertices[(i + 1) % vertices.size()] - start;
        if (cross(edge, point - start) < 0.0f) return false;
    }
    return true;
}

IntersectResult RaySolver::raySegmentIntersect(Vec2 origin, Vec2 dir, Vec2 p1, Vec2 p2) {
    const Vec2 edge = p2 - p1;
    const float denominator = cross(dir, edge);
    if (std::abs(denominator) <= 1e-6f * dir.len() * edge.len()) return {};

    // origin + t * dir = p1 + u * edge；u 在 [0, 1] 内才落在线段上。
    const Vec2 offset = p1 - origin;
    const float t = cross(offset, edge) / denominator;
    const float u = cross(offset, dir) / denominator;
    if (t <= kMinHitT || u < 0.0f || u > 1.0f) return {};

    const Vec2 normal = Vec2(-edge.y, edge.x).normalize();
    return {true, t, origin + dir * t, normal, dir};
}

Vec2 RaySolver::reflectDir(Vec2 inDir, Vec2 normal) {
    const Vec2 unitNormal = normal.normalize();
    return inDir - unitNormal * (2.0f * inDir.dot(unitNormal));
}

Vec2 RaySolver::refractDir(Vec2 inDir, Vec2 normal, float n1, float n2) {
    const Vec2 incoming = inDir.normalize();
    Vec2 facingNormal = normal.normalize();
    if (incoming.dot(facingNormal) > 0.0f) facingNormal = facingNormal * -1.0f;

    const float cosIn = std::clamp(-incoming.dot(facingNormal), 0.0f, 1.0f);
    const float ratio = n1 / n2;
    const float sinOutSquared = ratio * ratio * (1.0f - cosIn * cosIn);
    if (sinOutSquared > 1.0f) return reflectDir(incoming, facingNormal);

    const float cosOut = std::sqrt(1.0f - sinOutSquared);
    return (incoming * ratio + facingNormal * (ratio * cosIn - cosOut)).normalize();
}

RayResult RaySolver::traceRay(Vec2 origin, Vec2 dir, const std::vector<OpticalElement>& elements,
                              int depth, LightColor color) {
    RayResult result;
    result.path.push_back(origin);
    dir = dir.normalize();
    if (dir.x == 0.0f && dir.y == 0.0f) return result;

    for (int bounce = depth; bounce < MAX_DEPTH; ++bounce) {
        IntersectResult closest;
        const OpticalElement* closestElement = nullptr;
        auto checkEdge = [&](const OpticalElement& element, Vec2 start, Vec2 end) {
            const auto hit = raySegmentIntersect(origin, dir, start, end);
            if (hit.hit && (!closest.hit || hit.t < closest.t)) {
                closest = hit;
                closestElement = &element;
            }
        };

        for (const auto& element : elements) {
            if (element.type == MIRROR) {
                const auto mirror = mirrorSegment(element);
                checkEdge(element, mirror.start, mirror.end);
            } else if (element.type == PRISM) {
                const auto vertices = prismVertices(element);
                for (std::size_t i = 0; i < vertices.size(); ++i) {
                    checkEdge(element, vertices[i], vertices[(i + 1) % vertices.size()]);
                }
            } else if (element.type == RECEIVER) {
                // 接收器固定在关卡里，四条边与窗口坐标轴平行。
                const auto bounds = receiverBounds(element);
                const std::array<Vec2, 4> corners = {{
                    bounds.topLeft,
                    {bounds.bottomRight.x, bounds.topLeft.y},
                    bounds.bottomRight,
                    {bounds.topLeft.x, bounds.bottomRight.y}
                }};
                for (std::size_t i = 0; i < corners.size(); ++i) {
                    checkEdge(element, corners[i], corners[(i + 1) % corners.size()]);
                }
            }
        }

        if (!closestElement) {
            result.path.push_back(origin + dir * kEscapingRayLength);
            break;
        }

        result.path.push_back(closest.point);
        if (closestElement->type == RECEIVER) {
            // 光在接收器边缘停止传播，颜色匹配时才激活。
            if (closestElement->receiverColor == LightColor::Neutral || closestElement->receiverColor == color) {
                result.hitReceiverId = closestElement->id;
            }
            break;
        }
        origin = closest.point;
        if (closestElement->type == PRISM) {
            // 求交返回指向棱镜内部的法线。光同向表示进入，反向表示离开。
            const bool entering = dir.dot(closest.normal) > 0.0f;
            const float index = glassIndex(color);
            const float n1 = entering ? kAirIndex : index;
            const float n2 = entering ? index : kAirIndex;
            dir = refractDir(dir, closest.normal, n1, n2);
        } else {
            dir = reflectDir(dir, closest.normal).normalize();
        }
    }

    return result;
}
