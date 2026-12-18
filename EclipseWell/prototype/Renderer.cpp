#include "Renderer.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace {
sf::Color lightTint(LightColor color) {
    switch (color) {
        case LightColor::Red: return sf::Color(255, 115, 110);
        case LightColor::Green: return sf::Color(101, 240, 170);
        case LightColor::Blue: return sf::Color(121, 178, 255);
        case LightColor::Neutral: return sf::Color(255, 215, 82);
    }
    return sf::Color::White;
}

sf::Color receiverTint(LightColor color) {
    return color == LightColor::Neutral ? lightTint(LightColor::Green) : lightTint(color);
}

void drawSegment(sf::RenderTarget& win, Vec2 start, Vec2 end, float thickness, sf::Color color) {
    constexpr float kRadiansToDegrees = 180.0f / 3.14159265f;
    const Vec2 direction = end - start;
    sf::RectangleShape segment({direction.len(), thickness});
    segment.setOrigin(0.0f, thickness * 0.5f);
    segment.setPosition(start.x, start.y);
    segment.setRotation(std::atan2(direction.y, direction.x) * kRadiansToDegrees);
    segment.setFillColor(color);
    win.draw(segment);
}

void drawPanel(sf::RenderTarget& win, float x, float y, float width, float height, sf::Color color) {
    sf::RectangleShape panel({width, height});
    panel.setPosition(x, y);
    panel.setFillColor(color);
    win.draw(panel);
}
}

Renderer::Renderer() {
    const auto tryFont = [&](const std::filesystem::path& path, bool supportsChinese) {
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error) || !hudFont.loadFromFile(path.string())) {
            return false;
        }
        fontReady = true;
        chinese = supportsChinese;
        return true;
    };
#ifdef _WIN32
    if (const char* windows = std::getenv("WINDIR")) {
        const auto fonts = std::filesystem::path(windows) / "Fonts";
        if (tryFont(fonts / "msyh.ttc", true)) return;
        if (tryFont(fonts / "segoeui.ttf", false)) return;
    }
#else
    if (tryFont("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc", true)) return;
    if (tryFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", false)) return;
    tryFont("/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf", false);
#endif
}

void Renderer::resetDoorAnimation() {
    doorProgress = 0.0f;
}

void Renderer::clearBackground(sf::RenderTarget& win) {
    win.clear(sf::Color(23, 28, 36));
}

void Renderer::drawElement(sf::RenderTarget& win, const OpticalElement& elem, bool receiverLit, bool selected) {
    if (elem.type == MIRROR) {
        const MirrorSegment mirror = mirrorSegment(elem);
        const auto color = selected ? sf::Color(233, 247, 255) : sf::Color(163, 202, 243);
        drawSegment(win, mirror.start, mirror.end, elem.h, color);
    } else if (elem.type == RECEIVER) {
        const auto bounds = receiverBounds(elem);
        const Vec2 size = bounds.bottomRight - bounds.topLeft;
        sf::RectangleShape receiver({size.x, size.y});
        receiver.setPosition(bounds.topLeft.x, bounds.topLeft.y);
        const auto tint = receiverTint(elem.receiverColor);
        receiver.setFillColor(receiverLit ? tint : sf::Color(tint.r / 5, tint.g / 5, tint.b / 5));
        receiver.setOutlineColor(tint);
        receiver.setOutlineThickness(-2.0f);
        win.draw(receiver);

        sf::CircleShape sensor(5.0f);
        sensor.setOrigin(5.0f, 5.0f);
        sensor.setPosition(elem.pos.x, elem.pos.y);
        sensor.setFillColor(receiverLit ? sf::Color::White : tint);
        win.draw(sensor);
    } else if (elem.type == PRISM) {
        const auto vertices = prismVertices(elem);
        sf::ConvexShape prism(vertices.size());
        for (std::size_t i = 0; i < vertices.size(); ++i) {
            prism.setPoint(i, {vertices[i].x, vertices[i].y});
        }
        prism.setFillColor(sf::Color(63, 126, 153, 100));
        prism.setOutlineThickness(2.0f);
        prism.setOutlineColor(selected ? sf::Color(225, 249, 255) : sf::Color(124, 208, 233));
        win.draw(prism);
    }
}

void Renderer::drawLightPath(sf::RenderTarget& win, const std::vector<Vec2>& path, sf::Color color) {
    for (std::size_t i = 1; i < path.size(); ++i) {
        drawSegment(win, path[i - 1], path[i], 2.0f, color);
    }
}

void Renderer::drawDoor(sf::RenderTarget& win, const SceneState& state) {
    const float left = 650.0f;
    const float top = 170.0f;
    const float width = 84.0f;
    const float height = 140.0f;
    const auto status = state.doorOpen ? sf::Color(101, 240, 170) : sf::Color(231, 122, 104);

    sf::RectangleShape frame({width, height});
    frame.setPosition(left, top);
    frame.setFillColor(sf::Color(17, 22, 25));
    frame.setOutlineThickness(3.0f);
    frame.setOutlineColor(status);
    win.draw(frame);

    // 平滑插值让门板在动画的起点和终点减速。
    const float eased = doorProgress * doorProgress * (3.0f - 2.0f * doorProgress);
    const float closedWidth = width * 0.5f - 2.0f;
    const float panelWidth = closedWidth + (9.0f - closedWidth) * eased;
    sf::RectangleShape panel({panelWidth, height - 4.0f});
    panel.setFillColor(sf::Color(69, 80, 90));
    panel.setPosition(left + 1.0f, top + 2.0f);
    win.draw(panel);
    panel.setPosition(left + width - panelWidth - 1.0f, top + 2.0f);
    win.draw(panel);

    // 每个接收器对应门上方的一盏进度灯。
    const auto receiverCount = std::count_if(state.elements.begin(), state.elements.end(),
        [](const OpticalElement& element) { return element.type == RECEIVER; });
    constexpr float kSpacing = 20.0f;
    const float totalWidth = kSpacing * static_cast<float>(receiverCount - 1);
    float indicatorX = left + (width - totalWidth) * 0.5f - 5.0f;
    for (const auto& element : state.elements) {
        if (element.type != RECEIVER) continue;
        sf::CircleShape indicator(5.0f);
        indicator.setPosition(indicatorX, top - 20.0f);
        indicator.setFillColor(state.isReceiverActivated(element.id) ?
                               receiverTint(element.receiverColor) : sf::Color(83, 100, 106));
        win.draw(indicator);
        indicatorX += kSpacing;
    }
}

void Renderer::drawHud(sf::RenderTarget& win, const SceneState& state) {
    if (!fontReady) return;

    const sf::Color panel(32, 40, 51);
    const sf::Color textColor(238, 245, 255);
    const sf::Color detailColor(175, 190, 210);
    const sf::Color accent = state.doorOpen ? sf::Color(101, 240, 170) : sf::Color(163, 202, 243);
    drawPanel(win, 0, 0, kRoomWidth, kHeaderHeight, panel);
    drawPanel(win, 0, kHeaderHeight - 1, kRoomWidth, 1, sf::Color(62, 78, 98));
    drawPanel(win, 0, kHeaderHeight + kRoomHeight, kRoomWidth, kFooterHeight, panel);

    const auto write = [&](const std::string& text, float x, float y, unsigned size,
                           sf::Color color, bool rightAligned = false) {
        const auto decoded = sf::String::fromUtf8(text.begin(), text.end());
        sf::Text label(decoded, hudFont, size);
        label.setFillColor(color);
        if (rightAligned) {
            const auto bounds = label.getLocalBounds();
            x -= bounds.left + bounds.width;
        }
        label.setPosition(x, y);
        win.draw(label);
    };
    const char* const titlesZh[] = {u8"01  镜面反射", u8"02  棱镜折射", u8"03  色散分光"};
    const char* const titlesEn[] = {"01  Mirror reflection", "02  Prism refraction", "03  Color dispersion"};
    const char* const hintsZh[] = {
        u8"按住镜子一端，转动镜子，依次点亮两个接收器。",
        u8"按住棱镜向下拖，让折射光照到绿色接收器。",
        u8"移动棱镜，让红、绿、蓝三束光分别照到同色接收器。"
    };
    const char* const hintsEn[] = {
        "Drag one end of the mirror to light both receivers.",
        "Drag the prism down to bend the beam toward the green receiver.",
        "Move the prism so every beam reaches its matching receiver."
    };
    const int index = std::clamp(state.level, 1, 3) - 1;
    write(chinese ? titlesZh[index] : titlesEn[index], 22, 10, 25, textColor);
    write(chinese ? hintsZh[index] : hintsEn[index], 23, 50, 16, detailColor);

    const auto receiverCount = std::count_if(state.elements.begin(), state.elements.end(),
        [](const OpticalElement& element) { return element.type == RECEIVER; });
    const std::string progress = std::to_string(state.activatedReceiverIds.size()) + " / "
        + std::to_string(receiverCount) + (chinese ? u8"  已点亮" : "  lit");
    write(progress, 778, 12, 18, accent, true);
    write(chinese ? u8"1 / 2 / 3 切换关卡     R 重置" : "1 / 2 / 3  Switch level     R  Reset",
          22, kHeaderHeight + kRoomHeight + 8, 16, detailColor);
    const char* status = state.doorOpen ? (chinese ? u8"已通关" : "Level cleared")
                                       : (chinese ? u8"门已锁定" : "Door locked");
    write(status, 778, kHeaderHeight + kRoomHeight + 8, 16, accent, true);
}

void Renderer::draw(sf::RenderTarget& win, const SceneState& state, float deltaSeconds) {
    constexpr float kOpeningSeconds = 0.45f;
    if (state.doorOpen) {
        doorProgress = std::min(1.0f, doorProgress + deltaSeconds / kOpeningSeconds);
    } else {
        resetDoorAnimation();
    }
    clearBackground(win);
    drawDoor(win, state);

    for (const auto& el : state.elements) {
        const bool lit = el.type == RECEIVER && state.isReceiverActivated(el.id);
        drawElement(win, el, lit, el.id == state.selectedId);
    }
    const auto sourceColor = state.level == 3 ? sf::Color::White : lightTint(LightColor::Neutral);
    if (state.level == 3) {
        for (std::size_t i = 0; i < state.spectrumRays.size(); ++i) {
            drawLightPath(win, state.spectrumRays[i].path, lightTint(kSpectrum[i]));
        }

        // 三束光起点相同，把完全重合的前几段合成白光显示。
        const auto& red = state.spectrumRays[0].path;
        const auto& green = state.spectrumRays[1].path;
        const auto& blue = state.spectrumRays[2].path;
        const auto commonLength = std::min({red.size(), green.size(), blue.size()});
        for (std::size_t i = 1; i < commonLength; ++i) {
            if ((red[i] - green[i]).len() > 0.01f || (red[i] - blue[i]).len() > 0.01f) break;
            drawSegment(win, red[i - 1], red[i], 2.0f, sf::Color::White);
        }
    } else {
        drawLightPath(win, state.lastRay.path, sourceColor);
    }
    sf::CircleShape source(6.0f);
    source.setOrigin(6.0f, 6.0f);
    source.setPosition(state.lightSource.x, state.lightSource.y);
    source.setFillColor(sourceColor);
    win.draw(source);
    win.setView(win.getDefaultView());
    drawHud(win, state);
}
