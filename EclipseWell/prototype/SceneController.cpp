#include "SceneController.h"
#include <algorithm>
#include <cmath>

namespace {
std::optional<float> mouseAngle(Vec2 offset) {
    // 鼠标太靠近旋转中心时，微小移动就可能让角度剧烈变化。
    if (offset.dot(offset) < 16.0f) return std::nullopt;
    constexpr float kRadiansToDegrees = 180.0f / 3.14159265f;
    return std::atan2(offset.y, offset.x) * kRadiansToDegrees;
}
}

bool SceneState::isReceiverActivated(int id) const {
    return std::find(activatedReceiverIds.begin(), activatedReceiverIds.end(), id) != activatedReceiverIds.end();
}

void SceneController::initLevel(int level) {
    state = {};
    state.level = level;
    previousMouseAngle.reset();
    state.lightSource = Vec2(80, 300);

    if (level == 3) {
        state.elements.push_back({PRISM, 1, Vec2(305, 180), 0.0f, 90.0f, 150.0f});
        state.elements.push_back({RECEIVER, 2, Vec2(607, 205), 0.0f, 26.0f, 16.0f, LightColor::Red});
        state.elements.push_back({RECEIVER, 3, Vec2(607, 183), 0.0f, 26.0f, 16.0f, LightColor::Green});
        state.elements.push_back({RECEIVER, 4, Vec2(607, 157), 0.0f, 26.0f, 16.0f, LightColor::Blue});
        return;
    }

    if (level == 2) {
        state.elements.push_back({PRISM, 1, Vec2(305, 180), 0.0f, 90.0f, 150.0f});
        state.elements.push_back({RECEIVER, 2, Vec2(520, 220), 0.0f, 40.0f, 40.0f});
        return;
    }

    state.elements.push_back({MIRROR, 1, Vec2(250, 300), -45.f, 80.f, 6.f});
    // 镜子转到约 -30° 时，反射光会命中右上方的接收器。
    state.elements.push_back({RECEIVER, 2, Vec2(350, 125), 0.0f, 40.0f, 40.0f});
    // 镜子转到约 -60° 时，反射光会命中左上方的接收器。
    state.elements.push_back({RECEIVER, 3, Vec2(150, 125), 0.0f, 40.0f, 40.0f});
}

Vec2 SceneController::screenToWorld(sf::Vector2i screenPos) {
    // 窗口大小固定，没有相机缩放，坐标与窗口像素一一对应。
    return Vec2(static_cast<float>(screenPos.x), static_cast<float>(screenPos.y));
}

int SceneController::pickElement(Vec2 worldPt) {
    int selectedId = -1;
    float nearestDistance = 0.0f;
    constexpr float kPickMargin = 8.0f;
    for (const auto& element : state.elements) {
        if (element.type == PRISM && prismContains(element, worldPt)) return element.id;
        if (element.type != MIRROR) continue;

        const auto mirror = mirrorSegment(element);
        const Vec2 edge = mirror.end - mirror.start;
        const float edgeLengthSquared = edge.dot(edge);
        if (edgeLengthSquared <= 0.0f) continue;
        // 将鼠标投影到镜面所在直线，再限制到两个端点之间。
        const float along = std::clamp((worldPt - mirror.start).dot(edge) / edgeLengthSquared, 0.0f, 1.0f);
        const Vec2 closestPoint = mirror.start + edge * along;
        const float distance = (worldPt - closestPoint).len();
        if (distance <= element.h * 0.5f + kPickMargin &&
            (selectedId == -1 || distance < nearestDistance)) {
            selectedId = element.id;
            nearestDistance = distance;
        }
    }
    return selectedId;
}

void SceneController::dragElement(OpticalElement& elem, Vec2 worldPt) {
    if (elem.type == PRISM) {
        const Vec2 center = worldPt - prismDragOffset;
        const float halfWidth = elem.w * 0.5f;
        const float halfHeight = elem.h * 0.5f;
        elem.pos = {std::clamp(center.x, halfWidth, 800.0f - halfWidth),
                    std::clamp(center.y, halfHeight, 500.0f - halfHeight)};
        return;
    }

    const auto angle = mouseAngle(worldPt - elem.pos);
    if (angle && previousMouseAngle) {
        // 加上鼠标转过的角度，让镜子保留按下时与鼠标的角度差。
        const float delta = std::remainder(*angle - *previousMouseAngle, 360.0f);
        elem.angle = std::remainder(elem.angle + delta, 360.0f);
    }
    previousMouseAngle = angle;
}

void SceneController::updateFrame() {
    const Vec2 lightDir(1.0f, 0.0f);
    const auto activate = [&](int hitId) {
        if (hitId != -1 && !state.isReceiverActivated(hitId)) {
            state.activatedReceiverIds.push_back(hitId);
        }
    };

    if (state.level == 3) {
        for (std::size_t i = 0; i < kSpectrum.size(); ++i) {
            auto& ray = state.spectrumRays[i];
            ray = solver.traceRay(state.lightSource, lightDir, state.elements, 0, kSpectrum[i]);
            activate(ray.hitReceiverId);
        }
    } else {
        state.lastRay = solver.traceRay(state.lightSource, lightDir, state.elements);
        activate(state.lastRay.hitReceiverId);
    }

    const auto receiverCount = std::count_if(state.elements.begin(), state.elements.end(),
        [](const OpticalElement& element) { return element.type == RECEIVER; });
    state.doorOpen = receiverCount > 0 &&
                     state.activatedReceiverIds.size() == static_cast<std::size_t>(receiverCount);
}

void SceneController::handleMouseEvent(const sf::Event& event, sf::Vector2i mousePos) {
    const Vec2 wpt = screenToWorld(mousePos);
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        state.selectedId = pickElement(wpt);
        previousMouseAngle.reset();
        for (const auto& element : state.elements) {
            if (element.id == state.selectedId) {
                if (element.type == PRISM) {
                    prismDragOffset = wpt - element.pos;
                } else {
                    previousMouseAngle = mouseAngle(wpt - element.pos);
                }
                break;
            }
        }
    } else if (event.type == sf::Event::MouseMoved && state.selectedId != -1) {
        for (auto& element : state.elements) {
            if (element.id == state.selectedId) {
                dragElement(element, wpt);
                break;
            }
        }
    } else if (event.type == sf::Event::LostFocus ||
               (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left)) {
        state.selectedId = -1;
        previousMouseAngle.reset();
    }
}
