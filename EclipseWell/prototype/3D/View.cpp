#include "View.h"

#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

namespace room3d {
namespace {
const sf::Color ink(239, 241, 252);
const sf::Color muted(159, 181, 194);
const sf::Color cyan(125, 221, 255);
const sf::Color amber(255, 197, 108);
const sf::Color green(116, 242, 187);
const sf::Color night(9, 18, 28);
const sf::Color border(49, 71, 87);
const sf::Color card(17, 32, 45);
const std::array<sf::Color,6> accents{{amber, {104,206,238},{125,218,199},
                                       {255,183,105},{192,167,255},{252,201,120}}};
sf::Color bandColor(Band band) {
    switch (band) {
        case Band::Red: return {255,68,74};
        case Band::Green: return {65,244,142};
        case Band::Blue: return {83,158,255};
        case Band::White: return {235,248,255};
        case Band::Cool: return {58,198,255};
        case Band::Warm: return {255,158,52};
    }
    return amber;
}

void panel(sf::RenderTarget& target, float x, float y, float w, float h, sf::Color color) {
    sf::RectangleShape shape({w,h});
    shape.setPosition(x,y);
    shape.setFillColor(color);
    target.draw(shape);
}

void rounded(sf::RenderTarget& target, sf::FloatRect rect, float radius,
             sf::Color fill, sf::Color outline = sf::Color::Transparent) {
    constexpr int arc = 7;
    sf::ConvexShape shape(4 * (arc + 1));
    const sf::Vector2f centers[] = {
        {rect.left + rect.width - radius, rect.top + radius},
        {rect.left + rect.width - radius, rect.top + rect.height - radius},
        {rect.left + radius, rect.top + rect.height - radius},
        {rect.left + radius, rect.top + radius}
    };
    for (int corner = 0; corner < 4; ++corner) {
        for (int step = 0; step <= arc; ++step) {
            const float a = (corner - 1 + float(step) / arc) * pi * 0.5f;
            shape.setPoint(corner * (arc + 1) + step, centers[corner] +
                           sf::Vector2f(std::cos(a) * radius, std::sin(a) * radius));
        }
    }
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(-1.0f);
    target.draw(shape);
}

void dotMark(sf::RenderTarget& target, float x, float y, float radius, sf::Color color) {
    sf::CircleShape shape(radius, 24);
    shape.setPosition(x - radius, y - radius);
    shape.setFillColor(color);
    target.draw(shape);
}

const Vec3 lightDirection = unit({-0.5f, 1.0f, 0.7f});

sf::Uint8 byte(float v) { return sf::Uint8(std::clamp(v,0.f,255.f)); }

sf::Color shade(sf::Color color, Vec3 normal) {
    const float key = std::max(0.f, dot(normal, lightDirection));
    const float edge = std::max(0.f, .66f*normal.x - .72f*normal.z + .2f*normal.y);
    const float sky = .24f + .12f*normal.y;
    return {byte(color.r*(sky + .93f*key + .13f*edge)),
            byte(color.g*(sky + .04f + .91f*key + .29f*edge)),
            byte(color.b*(sky + .10f + .83f*key + .55f*edge))};
}

// Broad key light and a narrow cool strip reflected by polished hardware.
sf::Color metalShade(sf::Color color, Vec3 normal, Vec3 halfway) {
    const auto diffuse = shade(color, normal);
    const float h = std::max(0.f, dot(normal, halfway));
    const float h4 = h*h*h*h;
    const float h16 = h4*h4*h4*h4;
    const float spec = 44*h4*h4 + 123*h16*h16;
    const float band = std::max(0.f, 1.f - std::abs(normal.y-.24f)*6.f);
    const float rim = band*band*std::max(.18f, .44f-normal.z*.55f);
    return {byte(diffuse.r + spec + rim*64),byte(diffuse.g + spec + rim*125),
            byte(diffuse.b + spec*.92f + rim*179)};
}

std::string angleString(float angle) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << angle << u8"°";
    return out.str();
}

Vec3 rotateAroundY(Vec3 point, Vec3 pivot, float yaw) {
    const Vec3 local = point - pivot;
    const float c = std::cos(yaw), s = std::sin(yaw);
    return pivot + Vec3{c * local.x - s * local.z, local.y, s * local.x + c * local.z};
}
}

View::View() {
    textureReady = configureRaster(rasterWidth, rasterHeight) || configureRaster(648, 400);
    const auto tryFont = [&](const std::filesystem::path& path) {
        std::error_code error;
        if (!std::filesystem::is_regular_file(path, error) || !font.loadFromFile(path.string())) return false;
        fontReady = true;
        return true;
    };
#ifdef _WIN32
    if (const char* windows = std::getenv("WINDIR")) {
        const auto fonts = std::filesystem::path(windows) / "Fonts";
        if (!tryFont(fonts / "msyh.ttc") && !tryFont(fonts / "simhei.ttf")) tryFont(fonts / "simsun.ttc");
    }
#else
    if (!tryFont("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc")) {
        tryFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    }
#endif
}

bool View::configureRaster(int width, int height) {
    if (!texture.create(width, height)) return false;
    texture.setSmooth(true);
    lastSelection = -1;
    resizeBuffers(width, height);
    return true;
}

void SceneRaster::resizeBuffers(int width, int height) {
    if (width == rasterWidth && height == rasterHeight && depth.size()==size_t(width)*height) return;
    rasterWidth = width;
    rasterHeight = height;
    pixels.resize(width * height * 4);
    depth.resize(width * height);
    backdrop.resize(pixels.size());
    skyStage = -1;
}

// Match the actual onscreen rectangle on every resize. Movement, zoom and
// idle frames share one framebuffer, sample count and set of model meshes.
void View::fitCanvas(sf::RenderTarget& target,bool wide) {
    const auto top=wide?target.mapCoordsToPixel({0,0}):target.mapCoordsToPixel({sceneLeft,sceneTop});
    const auto end=wide?target.mapCoordsToPixel({windowWidth,windowHeight}):target.mapCoordsToPixel({sceneLeft+sceneWidth,sceneTop+sceneHeight});
    const sf::Vector2i next{std::max(1,end.x-top.x),std::max(1,end.y-top.y)};
    if (next==canvas) return;
    canvas=next;
    lastSelection=-1;
    skyStage=-1;
    if(gpu.resize(next.x,next.y)) {
        output=&gpu;
        rasterWidth=next.x;
        rasterHeight=next.y;
        backdrop.resize(size_t(rasterWidth)*rasterHeight*4);
    } else {
        output=nullptr;
        if(!configureRaster(next.x,next.y)) {
            const auto old=texture.getSize();
            resizeBuffers(int(old.x),int(old.y));
        }
    }
}

bool SceneRaster::hidden(Projected p,float tolerance) const {
    if(output) return output->occluded(p,tolerance);
    return depth[int(p.y)*rasterWidth+int(p.x)]>p.inverseDepth+tolerance;
}

void SceneRaster::drawSky(int stage) {
    if (skyStage==stage) return;
    skyStage=stage;
    const int w=rasterWidth,h=rasterHeight;
    const sf::Color skyColors[]={{64,109,134},{38,90,150},{39,135,135},
                                {96,82,126},{102,75,166},{26,75,161}};
    const auto tint=skyColors[stage];
    const float radius=.45f+.055f*stage;
    const float cx=stage%2==0 ? -.22f : 1.88f;
    const float cy=.37f+stage*.05f;
    // A grazing crescent at the edge of the playfield leaves the working area dark.
    for (int y=0;y<h;++y) {
        const float v=float(y)/h;
        for (int x=0;x<w;++x) {
            const float u=float(x)/h;
            const float dx=u-cx,dy=v-cy;
            const float d=std::sqrt(dx*dx+dy*dy)-radius;
            const float distance=std::abs(d);
            const float rim=1.f/(1.f+94.f*distance);
            const float corona=1.f/(1.f+560.f*distance);
            const float dawn=std::max(0.f,1.f-std::abs(v-.21f)*1.65f);
            const float sky=d<0 ? .014f : .07f+.14f*(1.f-v)+.11f*dawn;
            const float strength=sky+rim*(d<0 ? .41f : .72f);
            const float warm=stage==5 ? dawn*rim : .0f;
            auto* p=backdrop.data()+4*(y*w+x);
            p[0]=byte(2+tint.r*strength+152*corona+211*warm);
            p[1]=byte(4+tint.g*strength+145*corona+86*warm);
            p[2]=byte(11+tint.b*strength+142*corona);
            p[3]=255;
        }
    }
    std::uint32_t seed=143+stage;
    const auto random=[&]() { seed=seed*1664525u+1013904223u; return seed>>8; };
    // The same star coordinates survive the switch from preview to full resolution.
    for (int i=0;i<820;++i) {
        const int x=int((random() / 16777216.f)*w), y=int((random() / 16777216.f)*h);
        const int light=i%41==0 ? 212 : 21+random()%97;
        const float dx=float(x)/h-cx, dy=float(y)/h-cy;
        if (dx*dx+dy*dy < radius*radius) continue;
        const float scale=float(w)/sceneWidth;
        const int r=std::max(1,int(scale*(light>180 ? 3.f : .85f)));
        for(int a=-r;a<=r;++a) for(int b=-r;b<=r;++b) {
            if(x+a<0 || y+b<0 || x+a>=w || y+b>=h) continue;
            auto* p=backdrop.data()+4*((y+b)*w+x+a);
            const float f=light/(1.f+(a*a+b*b)*5.f/(scale*scale));
            p[0]=byte(p[0]+f*.78f);
            p[1]=byte(p[1]+f*.93f);
            p[2]=byte(p[2]+f);
        }
    }
}

ViewArt readViewArt(const std::filesystem::path& directory) {
    ViewArt art;
    const auto load = [](sf::Image& image, const std::filesystem::path& path) {
        std::ifstream in(path, std::ios::binary | std::ios::ate);
        const auto bytes = in.tellg();
        if (bytes <= 0 || bytes > 32 * 1024 * 1024) return;
        std::vector<char> content(static_cast<std::size_t>(bytes));
        in.seekg(0);
        if (in.read(content.data(), static_cast<std::streamsize>(content.size()))) {
            image.loadFromMemory(content.data(), content.size());
        }
    };
    load(art.cover, directory / "chamber.png");
    load(art.deck, directory / "deck.png");
    return art;
}

void View::applyArt(ViewArt art) {
    if (art.cover.getSize().x && coverArt.loadFromImage(art.cover)) coverArt.setSmooth(true);
    stationCached=false;
    gpu.setDeck(art.deck);
    deckArt = std::make_shared<sf::Image>(std::move(art.deck));
    previewsReady = 0;
    lastSelection = -1;
}

void View::loadArt(const std::filesystem::path& directory) {
    applyArt(readViewArt(directory));
}

SceneRaster::Projected SceneRaster::project(Vec3 point) const {
    const Vec3 offset = point - eye;
    const float z = dot(offset, forward);
    if (z < 0.2f) return {};
    return {rasterWidth * 0.5f + zoom * dot(offset, right) / z,
            rasterHeight * 0.50f - zoom * dot(offset, up) / z, 1.0f / z};
}

void SceneRaster::pixel(int x, int y, float inverseDepth, sf::Color color, bool writeDepth) {
    if (x < 0 || x >= rasterWidth || y < 0 || y >= rasterHeight) return;
    const int i = y * rasterWidth + x;
    if (inverseDepth < depth[i]) return;
    if (writeDepth) depth[i] = inverseDepth;
    auto* rgba = pixels.data() + i * 4;
    if (color.a == 255) {
        rgba[0] = color.r;
        rgba[1] = color.g;
        rgba[2] = color.b;
        rgba[3] = 255;
        return;
    }
    const unsigned alpha = color.a;
    rgba[0] = static_cast<sf::Uint8>((rgba[0] * (255 - alpha) + color.r * alpha) / 255);
    rgba[1] = static_cast<sf::Uint8>((rgba[1] * (255 - alpha) + color.g * alpha) / 255);
    rgba[2] = static_cast<sf::Uint8>((rgba[2] * (255 - alpha) + color.b * alpha) / 255);
    rgba[3] = 255;
}

void SceneRaster::triangle(Vec3 a, Vec3 b, Vec3 c, sf::Color color, bool deckTexture, bool writeDepth,
                    const sf::Color* cornerColors) {
    const auto p = project(a), q = project(b), r = project(c);
    if (!p.inverseDepth || !q.inverseDepth || !r.inverseDepth) {
        // During inspection a large deck plate may straddle the near plane.
        // Clip it instead of throwing the entire visible half of the plate away.
        if (!p.inverseDepth && !q.inverseDepth && !r.inverseDepth) return;
        const Vec3 input[]{a,b,c};
        const sf::Color shadeIn[]{color,cornerColors?cornerColors[0]:color,cornerColors?cornerColors[1]:color};
        Vec3 poly[4];
        sf::Color tones[4];
        int n=0;
        for(int i=0;i<3;++i) {
            const int j=(i+1)%3;
            const float da=dot(input[i]-eye,forward)-.201f;
            const float db=dot(input[j]-eye,forward)-.201f;
            if(da>=0) {poly[n]=input[i]; tones[n++]=shadeIn[i];}
            if((da>=0)==(db>=0)) continue;
            const float t=da/(da-db);
            poly[n]=input[i]+(input[j]-input[i])*t;
            const auto mix=[t](int l,int h) { return byte(l+(h-l)*t); };
            const auto s=shadeIn[i], e=shadeIn[j];
            tones[n++]={mix(s.r,e.r),mix(s.g,e.g),mix(s.b,e.b),mix(s.a,e.a)};
        }
        for(int i=1;i+1<n;++i)
            triangle(poly[0],poly[i],poly[i+1],tones[0],deckTexture,writeDepth,cornerColors?tones+i:nullptr);
        return;
    }
    const float area = (q.x - p.x)*(r.y - p.y) - (q.y - p.y)*(r.x - p.x);
    if (std::abs(area) < 0.001f) return;
    const int x0 = std::max(0, static_cast<int>(std::floor(std::min({p.x, q.x, r.x}))));
    const int x1 = std::min(rasterWidth - 1, static_cast<int>(std::ceil(std::max({p.x, q.x, r.x}))));
    const int y0 = std::max(0, static_cast<int>(std::floor(std::min({p.y, q.y, r.y}))));
    const int y1 = std::min(rasterHeight - 1, static_cast<int>(std::ceil(std::max({p.y, q.y, r.y}))));
    if (x0 > x1 || y0 > y1) return;
    if (output) {
        output->face(p,q,r,color,cornerColors,writeDepth,deckTexture,a,b,c);
        return;
    }
    const float invArea = 1.0f / area;
    const float uDx = (r.y - p.y) * invArea, uDy = (p.x - r.x) * invArea;
    const float vDx = (p.y - q.y) * invArea, vDy = (q.x - p.x) * invArea;
    const float depthU = q.inverseDepth - p.inverseDepth, depthV = r.inverseDepth - p.inverseDepth;
    const auto artSize = deckTexture && deckArt ? deckArt->getSize() : sf::Vector2u{};
    const auto* texels = artSize.x && artSize.y ? deckArt->getPixelsPtr() : nullptr;
    const float s0 = a.x * p.inverseDepth, sU = b.x * q.inverseDepth - s0, sV = c.x * r.inverseDepth - s0;
    const float t0 = a.z * p.inverseDepth, tU = b.z * q.inverseDepth - t0, tV = c.z * r.inverseDepth - t0;
    for (int y = y0; y <= y1; ++y) {
        const float dy = y + .5f - p.y;
        const float uRow = uDy * dy, vRow = vDy * dy;
        int left=x0, rightEdge=x1;
        if (x1-x0>64) {
            // Near-plane clipping can leave long skinny triangles. Bound the
            // current scanline before evaluating individual depth/texture samples.
            float lo=float(rasterWidth), hi=-1;
            const float row=y+.5f;
            const auto intersect=[&](Projected a,Projected b) {
                if (row<std::min(a.y,b.y) || row>std::max(a.y,b.y) || a.y==b.y) return;
                const float x=a.x+(row-a.y)*(b.x-a.x)/(b.y-a.y);
                lo=std::min(lo,x);
                hi=std::max(hi,x);
            };
            intersect(p,q); intersect(q,r); intersect(r,p);
            left=std::max(left,int(lo)-1);
            rightEdge=std::min(rightEdge,int(hi)+1);
        }
        for (int x = left; x <= rightEdge; ++x) {
            const float dx = x + .5f - p.x;
            const float u = uDx * dx + uRow, v = vDx * dx + vRow;
            constexpr float edgeEpsilon = 1e-6f;
            if (u >= -edgeEpsilon && v >= -edgeEpsilon && u + v <= 1 + edgeEpsilon) {
                const float inverseDepth = p.inverseDepth + u * depthU + v * depthV;
                const int index=y*rasterWidth+x;
                if (inverseDepth<depth[index]) continue;
                auto* rgba=pixels.data()+4*index;
                if (!texels && !cornerColors && color.a==255) {
                    if (writeDepth) depth[index]=inverseDepth;
                    rgba[0]=color.r;
                    rgba[1]=color.g;
                    rgba[2]=color.b;
                    continue;
                }
                sf::Color shaded=color;
                if (texels) {
                    // Perspective-correct sample of the deck at the original world point.
                    const float uvScale = .24f / inverseDepth;
                    const float s = (s0 + sU * u + sV * v) * uvScale;
                    const float t = (t0 + tU * u + tV * v) * uvScale;
                    const unsigned tx = std::min(artSize.x - 1, static_cast<unsigned>((s - std::floor(s)) * artSize.x));
                    const unsigned ty = std::min(artSize.y - 1, static_cast<unsigned>((t - std::floor(t)) * artSize.y));
                    const auto* sample = texels + 4 * (ty * artSize.x + tx);
                    if (writeDepth) depth[index]=inverseDepth;
                    // Cool grazing light from the back rail and a softer centre pool.
                    const float falloff = 1.f/(1.f + .78f*s*s + .54f*t*t);
                    const float rim = std::max(0.f,-t-.28f);
                    rgba[0]=byte(1 + sample[0]*.18f + falloff*9 + rim*3);
                    rgba[1]=byte(5 + sample[1]*.32f + falloff*21 + rim*19);
                    rgba[2]=byte(11 + sample[2]*.48f + falloff*31 + rim*29);
                    continue;
                } else if (cornerColors) {
                    const auto blend = [&](sf::Uint8 sf::Color::* channel) {
                        const float value = color.*channel + u * (cornerColors[0].*channel - color.*channel)
                                                           + v * (cornerColors[1].*channel - color.*channel);
                        return static_cast<sf::Uint8>(std::clamp(value + .5f, 0.0f, 255.0f));
                    };
                    shaded = {blend(&sf::Color::r),blend(&sf::Color::g),blend(&sf::Color::b),blend(&sf::Color::a)};
                }
                pixel(x, y, inverseDepth, shaded, writeDepth);
            }
        }
    }
}

void SceneRaster::quad(const Quad& face, sf::Color color, bool deckTexture, bool writeDepth) {
    triangle(face[0], face[1], face[2], color, deckTexture, writeDepth);
    triangle(face[0], face[2], face[3], color, deckTexture, writeDepth);
}

void SceneRaster::gradient(const Quad& face, const std::array<sf::Color,4>& colors, bool writeDepth) {
    triangle(face[0], face[1], face[2], colors[0], false, writeDepth, &colors[1]);
    const sf::Color diagonal[] = {colors[2],colors[3]};
    triangle(face[0], face[2], face[3], colors[0], false, writeDepth, diagonal);
}

bool SceneRaster::clipFront(Vec3& a,Vec3& b) const {
    const float x=dot(a-eye,forward)-.201f,y=dot(b-eye,forward)-.201f;
    if(x<0 && y<0) return false;
    if(x<0) a=a+(b-a)*(x/(x-y));
    else if(y<0) b=b+(a-b)*(y/(y-x));
    return true;
}

void SceneRaster::line(Vec3 a, Vec3 b, sf::Color color, int radius) {
    if(!clipFront(a,b)) return;
    const auto p = project(a), q = project(b);
    if (!p.inverseDepth || !q.inverseDepth) return;
    const float dx = q.x - p.x, dy = q.y - p.y;
    if (output) {
        const float scale=float(rasterWidth)/sceneWidth;
        output->stroke(p,q,std::max(1.f,(radius>0 ? 2.f*radius+.45f : .70f)*scale),color);
        return;
    }
    // Close-up views can project a long line thousands of pixels beyond the screen.
    // Rasterize only the interval that can affect the viewport.
    float enter = 0.0f, leave = 1.0f;
    const auto clip = [&](float start, float delta, float low, float high) {
        if (std::abs(delta) < 1e-6f) return start >= low && start <= high;
        float l = (low - start) / delta, h = (high - start) / delta;
        if (l > h) std::swap(l,h);
        enter = std::max(enter,l);
        leave = std::min(leave,h);
        return enter <= leave;
    };
    radius = static_cast<int>(std::lround(radius * (float(rasterWidth) / sceneWidth)));
    const int margin = std::max(1,radius);
    if (!clip(p.x,dx,-margin,rasterWidth-1+margin) ||
        !clip(p.y,dy,-margin,rasterHeight-1+margin)) return;
    if (radius == 0) {
        // Share coverage across the two pixels beside a thin projected edge.
        const bool shallow = std::abs(dx) >= std::abs(dy);
        const float major = shallow ? p.x : p.y, advance = shallow ? dx : dy;
        const float minor = shallow ? p.y : p.x, across = shallow ? dy : dx;
        const float first = major + advance * enter, last = major + advance * leave;
        const int from = static_cast<int>(std::lround(std::min(first,last) - .5f));
        const int to = static_cast<int>(std::lround(std::max(first,last) - .5f));
        for (int i = from; i <= to; ++i) {
            const float t = std::abs(advance) < 1e-6f ? enter :
                std::clamp((i + .5f - major) / advance, enter, leave);
            const float position = minor + across * t - .5f;
            const int edge = static_cast<int>(std::floor(position));
            const float coverage = position - edge;
            const float z = p.inverseDepth + (q.inverseDepth - p.inverseDepth) * t + .00010f;
            if (rasterWidth >= 1500) {
                const float width = rasterWidth * (.70f/sceneWidth);
                const int side = int(std::ceil(width*.5f+.5f));
                auto sample = color;
                for(int j=edge-side+1;j<=edge+side;++j) {
                    sample.a=byte(color.a*std::clamp(.5f+.5f*width-std::abs(position-j),0.f,1.f));
                    if(sample.a) pixel(shallow?i:j,shallow?j:i,z,sample,false);
                }
                continue;
            }
            sf::Color blend = color;
            blend.a = static_cast<sf::Uint8>(std::lround((1.0f - coverage) * color.a));
            if (blend.a) pixel(shallow ? i : edge, shallow ? edge : i, z, blend, false);
            blend.a = static_cast<sf::Uint8>(std::lround(coverage * color.a));
            if (blend.a) pixel(shallow ? i : edge + 1, shallow ? edge + 1 : i, z, blend, false);
        }
        return;
    }
    const int steps = std::max(1, static_cast<int>(std::ceil(std::max(std::abs(dx),std::abs(dy))*(leave-enter))));
    for (int i = 0; i <= steps; ++i) {
        const float t = enter + (leave-enter)*static_cast<float>(i) / steps;
        const int x = static_cast<int>(std::lround(p.x + dx*t));
        const int y = static_cast<int>(std::lround(p.y + dy*t));
        const float z = p.inverseDepth + (q.inverseDepth - p.inverseDepth)*t + 0.00010f;
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (dx*dx + dy*dy <= radius*radius) pixel(x + dx, y + dy, z, color, false);
            }
        }
    }
}

void SceneRaster::box(Box bounds, sf::Color color, bool edges, float yaw, Vec3 pivot) {
    const auto a = bounds.min, b = bounds.max;
    std::array<Vec3, 8> corners{{
        a, {b.x,a.y,a.z}, {b.x,b.y,a.z}, {a.x,b.y,a.z},
        {a.x,a.y,b.z}, {b.x,a.y,b.z}, b, {a.x,b.y,b.z}
    }};
    if (yaw != 0.0f) {
        for (auto& point : corners) point = rotateAroundY(point, pivot, yaw);
    }
    constexpr int faces[6][4] = {{0,3,2,1}, {4,5,6,7}, {0,4,7,3}, {1,2,6,5}, {0,1,5,4}, {3,7,6,2}};
    for (const auto& face : faces) {
        const Quad points{corners[face[0]], corners[face[1]], corners[face[2]], corners[face[3]]};
        const Vec3 normal = unit(cross(points[1]-points[0], points[2]-points[0]));
        if (dot(normal,eye-points[0]) > 0) quad(points, shade(color, normal));
    }
    if (edges) {
        for (const auto& face : faces) {
            for (int i = 0; i < 4; ++i) line(corners[face[i]], corners[face[(i+1)%4]], {100,112,120});
        }
    }
}

void SceneRaster::enclosure(Vec3 center, Vec3 halfSize, float bevel, sf::Color color) {
    const auto outline = [&](float x, float inset) {
        const float y = halfSize.y - inset, z = halfSize.z - inset;
        const float corner = bevel;
        return std::array<Vec3,8>{{
            center+Vec3{x,-y,z-corner}, center+Vec3{x,-y+corner,z},
            center+Vec3{x,y-corner,z}, center+Vec3{x,y,z-corner},
            center+Vec3{x,y,-z+corner}, center+Vec3{x,y-corner,-z},
            center+Vec3{x,-y+corner,-z}, center+Vec3{x,-y,-z+corner}
        }};
    };
    const std::array rings{
        outline(-halfSize.x,bevel), outline(-halfSize.x+bevel,0),
        outline(halfSize.x-bevel,0), outline(halfSize.x,bevel)
    };
    const Vec3 halfway = unit(lightDirection + unit(eye-center));
    for (int i = 0; i < 8; ++i) {
        const int next = (i+1) % 8;
        for (std::size_t j = 0; j + 1 < rings.size(); ++j) {
            const Quad face{rings[j][i],rings[j+1][i],rings[j+1][next],rings[j][next]};
            const auto normal = unit(cross(face[1]-face[0],face[3]-face[0]));
            quad(face, metalShade(color, normal, halfway));
        }
        if (i > 0 && i < 7) {
            triangle(rings.front()[0],rings.front()[i],rings.front()[next],shade(color,{-1,0,0}));
            triangle(rings.back()[0],rings.back()[i],rings.back()[next],shade(color,{1,0,0}));
        }
    }
}

void SceneRaster::tube(Vec3 center, Vec3 axis, float length, float radius, sf::Color color,
                float tipRadius, float bore, bool polished) {
    const Vec3 offset=center-eye;
    const float reach=std::max(radius,tipRadius)+.5f*length;
    const float z=dot(offset,forward);
    if (z+reach<.2f || (std::abs(dot(offset,right))-reach)*zoom>(z+reach)*rasterWidth*.5f ||
        (std::abs(dot(offset,up))-reach)*zoom>(z+reach)*rasterHeight*.5f) return;
    static const auto makeCircle = [](int count) {
        std::array<Vec3,64> points{};
        for (int i = 0; i < count; ++i) {
            const float angle = 2*pi*i/count;
            points[i] = {std::cos(angle),std::sin(angle),0.0f};
        }
        return points;
    };
    static const auto smallCircle = makeCircle(10);
    static const auto standardCircle = makeCircle(20);
    static const auto polishedCircle = makeCircle(32);
    static const auto fineCircle = makeCircle(64);
    const bool fine = (output || rasterWidth > 1200) && radius > .11f;
    const bool small = std::max(radius,tipRadius)*zoom < 5.f*z;
    const int sides = small ? 10 : fine ? (polished ? 64 : 32) : (polished ? 32 : 20);
    const auto& circle = small ? smallCircle : sides==64 ? fineCircle : (sides==32 ? polishedCircle : standardCircle);
    const Vec3 normal = unit(axis);
    const Vec3 halfway = polished ? unit(lightDirection + unit(eye-center)) : Vec3{};
    const auto surface = [&](Vec3 direction) {
        return polished ? metalShade(color, direction, halfway) : shade(color, direction);
    };
    const Vec3 reference = std::abs(normal.y) > .90f ? Vec3{1,0,0} : Vec3{0,1,0};
    const Vec3 u = unit(cross(reference, normal)), v = cross(normal, u);
    const Vec3 bottom = center - normal * (.5f * length);
    const Vec3 top = center + normal * (.5f * length);
    const sf::Color back = surface(normal * -1), front = surface(normal);
    const bool seeFront=dot(eye-top,normal)>0, seeBack=dot(eye-bottom,normal)<0;
    for (int i = 0; i < sides; ++i) {
        const auto a = circle[i], b = circle[(i+1)%sides];
        const Vec3 r = u * a.x + v * a.y;
        const Vec3 s = u * b.x + v * b.y;
        const Quad side{bottom + r*radius, bottom + s*radius, top + s*tipRadius, top + r*tipRadius};
        const auto outerNormal=cross(side[1]-side[0],side[3]-side[0]);
        if (dot(outerNormal,eye-side[0])>0) {
            if (fine) {
                const Vec3 taper=normal*((radius-tipRadius)/length);
                const auto left=surface(unit(r+taper)), rightColor=surface(unit(s+taper));
                gradient(side,{left,rightColor,rightColor,left});
            } else quad(side,surface(unit(outerNormal)));
        }
        if (bore > 0.0f) {
            if (seeFront) quad({top + r*bore, top + r*tipRadius, top + s*tipRadius, top + s*bore}, front);
            if (seeBack) quad({bottom + r*bore, bottom + s*bore, bottom + s*radius, bottom + r*radius}, back);
            quad({bottom + r*bore, top + r*bore, top + s*bore, bottom + s*bore},
                 shade(color, unit((r+s)*-1.0f)));
        } else {
            if (seeFront) triangle(top, top + r*tipRadius, top + s*tipRadius, front);
            if (seeBack) triangle(bottom, bottom + s*radius, bottom + r*radius, back);
        }
    }
}

void SceneRaster::opticalFrame(const Quad& aperture, Vec3 normal, sf::Color shell, sf::Color trim) {
    const Vec3 center = (aperture[0] + aperture[2]) * .5f;
    const Vec3 halfway = unit(lightDirection + unit(eye-center));
    std::array<Vec3,8> outer{};
    for (int i = 0; i < 4; ++i) {
        const Vec3 expanded = center + (aperture[i] - center) * 1.23f;
        const Vec3 previous = center + (aperture[(i+3)%4] - center) * 1.23f;
        const Vec3 next = center + (aperture[(i+1)%4] - center) * 1.23f;
        outer[2*i] = expanded + (previous - expanded) * .13f;
        outer[2*i+1] = expanded + (next - expanded) * .13f;
    }
    const Vec3 flange = normal * .063f;
    for (int i = 0; i < 8; ++i) {
        const Vec3 a = outer[i], b = outer[(i + 1) % 8];
        const Vec3 lateral = unit(cross(b-a,normal));
        const Quad side{a-flange,b-flange,b+flange,a+flange};
        quad(side, metalShade(shell, lateral, halfway));
        for (float sign : {-1.f, 1.f}) {
            const Vec3 lip = flange * sign;
            const Vec3 front = normal * (sign * .102f);
            const Vec3 shoulderA = center + (a-center)*.975f + front;
            const Vec3 shoulderB = center + (b-center)*.975f + front;
            const Vec3 innerA = aperture[i/2], innerB = aperture[((i + 1) % 8)/2];
            const Vec3 gasketA = center + (innerA-center)*1.027f + front;
            const Vec3 gasketB = center + (innerB-center)*1.027f + front;
            quad({a+lip,b+lip,shoulderB,shoulderA},
                 metalShade(shell, unit(lateral+normal*sign), halfway));
            const auto edgeA=gasketA+(shoulderA-gasketA)*.22f;
            const auto edgeB=gasketB+(shoulderB-gasketB)*.22f;
            quad({gasketA,edgeA,edgeB,gasketB},{18,32,46});
            quad({edgeA,shoulderA,shoulderB,edgeB},metalShade(shell,normal*sign,halfway));
            line(edgeA,edgeB,{235,164,83});
            quad({innerA,gasketA,gasketB,innerB},{39,52,64});
            line(shoulderA,shoulderB,trim);
        }
    }
}

void SceneRaster::drawEmitter(Vec3 source, sf::Color signal, bool elevated) {
    const sf::Color enamel{208,223,222}, steel{105,135,155}, body{42,57,76};
    const Vec3 axial{1,0,0}, vertical{0,1,0};
    const auto part = [&](Vec3 low, Vec3 high, sf::Color color) {
        box({source + low, source + high}, color);
    };
    // The optical axis passes through the recessed lens. All housing is behind the exit.
    enclosure(source+Vec3{-.85f,0,0},{.37f,.37f,.405f},.072f,body);
    enclosure(source+Vec3{-.85f,.001f,0},{.29f,.329f,.433f},.037f,enamel);
    enclosure(source+Vec3{-.85f,.371f,0},{.282f,.066f,.276f},.030f,steel);
    part({-1.056f,.434f,-.185f}, {-.665f,.451f,.162f}, {24,37,54});
    part({-1.016f,.452f,-.15f}, {-.83f,.458f,-.092f}, signal);
    for (int i = 0; i < 3; ++i) {
        const float z = -.028f + i*.059f;
        part({-.979f,.452f,z}, {-.853f,.457f,z+.019f}, i == 2 ? signal : steel);
    }
    const auto barrel = [&](float x, float length, float radius, float tip, sf::Color color, float bore = 0.f) {
        tube(source + axial*x,axial,length,radius,color,tip,bore,true);
    };
    for (float side : {-1.f,1.f}) {
        const float z = .438f * side;
        part({-1.076f,-.17f,z-.008f},{-.622f,.14f,z+.008f},body);
        for (int i = 0; i < 6; ++i) {
            const float y = -.129f + i*.040f;
            part({-1.03f,y,z-.014f},{-.665f,y+.018f,z+.014f},steel);
        }
        for (float x : {-1.068f,-.631f}) {
            for (float y : {-.216f,.216f}) {
                const Vec3 screw = source+Vec3{x,y,.438f*side};
                tube(screw,{0,0,side},.019f,.029f,steel,.023f);
                const Vec3 face = screw+Vec3{0,0,.010f*side};
                line(face-axial*.014f,face+axial*.014f,body);
            }
        }
    }

    barrel(-.497f,.19f,.333f,.369f,steel);
    barrel(-.329f,.24f,.348f,.330f,body);
    for (float x : {-.449f,-.395f,-.341f,-.287f}) barrel(x,.023f,.385f,.376f,steel);
    barrel(-.160f,.204f,.374f,.322f,enamel,.211f);
    barrel(-.057f,.044f,.321f,.313f,body,.246f);
    barrel(-.029f,.017f,.308f,.303f,signal,.277f);
    barrel(-.040f,.030f,.272f,.265f,steel,.230f);
    barrel(-.092f,.048f,.210f,.231f,{55,100,132},.169f);
    barrel(-.073f,.031f,.174f,.160f,{54,116,139});
    barrel(-.050f,.017f,.102f,.079f,signal);
    barrel(-.039f,.007f,.052f,.043f,{245,247,223});

    // Recessed objective with a luminous iris under a domed, coated lens.
    const sf::Color copper{247,148,58}, graphite{19,29,47};
    barrel(-.200f,.029f,.385f,.381f,graphite,.311f);
    barrel(-.177f,.018f,.377f,.372f,copper,.314f);
    barrel(-.084f,.025f,.346f,.335f,steel,.307f);
    barrel(-.036f,.022f,.258f,.250f,copper,.232f);
    const auto rimPoint=[&](float x,float r,float theta) {
        return source+Vec3{x,r*std::cos(theta),r*std::sin(theta)};
    };
    const int slices=(output || rasterWidth>1200)?64:32;
    for(int i=0;i<slices;++i) {
        const float a=i*2*pi/slices, b=(i+1)*2*pi/slices;
        const auto ring=[&](float r0,float r1,float x0,float x1,sf::Color inner,sf::Color outer) {
            gradient({rimPoint(x0,r0,a),rimPoint(x1,r1,a),rimPoint(x1,r1,b),rimPoint(x0,r0,b)},
                     {inner,outer,outer,inner});
        };
        ring(.0f,.052f,-.009f,-.012f,{255,255,250},{255,253,218});
        ring(.052f,.10f,-.012f,-.016f,signal,{183,103,42});
        ring(.10f,.19f,-.016f,-.036f,{28,101,142},{3,25,51});
        ring(.19f,.214f,-.036f,-.043f,{12,38,66},{90,210,255});
        ring(.214f,.232f,-.043f,-.047f,graphite,steel);
        if(i%(slices/16)==0)
            line(rimPoint(-.016f,.273f,a),rimPoint(-.016f,.299f,a),graphite);
    }
    // Axial ribs, brass fasteners and a power conduit with a curved strain relief.
    for(float sign:{-1.f,1.f}) {
        const float z=sign*.449f;
        part({-1.05f,.181f,z-.005f},{-.66f,.202f,z+.005f},graphite);
        part({-1.04f,.183f,z-.009f},{-.82f,.201f,z+.009f},signal);
        for(float y:{-.29f,.28f}) {
            tube(source+Vec3{-.85f,y,sign*.405f},axial,.67f,.044f,steel,.044f,0,true);
            for(float x:{-1.14f,-.56f})
                tube(source+Vec3{x,y,sign*.405f},axial,.063f,.057f,copper,.057f,0,true);
        }
    }

    const Vec3 pedestal = source + Vec3{-.77f,-source.y,0};
    const float platform = elevated ? 2.30f : .20f;
    // Cantilever the mounting plate from the deck's outer structural rim.
    box({pedestal+Vec3{-.63f,-.24f,-.56f},pedestal+Vec3{.70f,-.014f,.56f}},steel);
    for (float z : {-.40f,.40f}) {
        box({pedestal+Vec3{-.50f,-.46f,z-.08f},pedestal+Vec3{.69f,-.24f,z+.08f}},body);
    }
    line(pedestal+Vec3{-.637f,-.08f,-.46f},pedestal+Vec3{-.637f,-.08f,.46f},signal,1);
    box({pedestal + Vec3{-.52f,0,-.49f},pedestal + Vec3{.45f,.14f,.49f}},body);
    for (float z : {-.29f,.29f}) {
        box({pedestal+Vec3{-.22f,.14f,z-.09f},pedestal+Vec3{.15f,platform,z+.09f}},steel);
        if (elevated) {
            const Vec3 start = pedestal + Vec3{-.38f,.19f,z};
            const Vec3 end = pedestal + Vec3{.08f,2.26f,z};
            const Vec3 delta = end - start;
            tube((start+end)*.5f,delta,std::sqrt(dot(delta,delta)),.042f,body,.042f);
        }
    }
    enclosure(pedestal+Vec3{-.04f,platform+.06f,0},{.34f,.060f,.40f},.021f,enamel);
    const float lift = source.y - .38f - (platform+.12f);
    if (lift > 0) {
        const Vec3 root=pedestal+vertical*(platform+.12f);
        tube(root+vertical*(lift*.5f),vertical,lift,.225f,body,.168f,0,true);
        tube(root+vertical*.047f,vertical,.094f,.30f,steel,.258f,0,true);
        tube(root+vertical*.112f,vertical,.039f,.242f,copper,.242f,0,true);
        tube(root+vertical*(lift-.055f),vertical,.123f,.222f,steel,.308f,0,true);
        for(int i=0;i<8;++i) {
            const float a=i*pi/4;
            const Vec3 r{std::cos(a),0,std::sin(a)};
            const auto low=root+r*.206f+vertical*.114f;
            const auto high=root+r*.171f+vertical*(lift-.10f);
            tube((low+high)*.5f,high-low,std::sqrt(dot(high-low,high-low)),.021f,steel,.021f,0,true);
        }
    }
    const Vec3 plug=source+Vec3{-1.19f,-.18f,.215f};
    const Vec3 socket=pedestal+Vec3{-.26f,platform+.13f,.26f};
    tube(plug,axial,.21f,.087f,copper,.072f,0,true);
    tube(socket,vertical,.07f,.063f,steel,.075f,0,true);
    Vec3 prev=plug;
    for(int i=1;i<=12;++i) {
        const float t=i/12.f;
        const Vec3 next=plug*(1-t)+socket*t+Vec3{-.31f,-.11f,.065f}*(4*t*(1-t));
        const Vec3 d=next-prev;
        tube((prev+next)*.5f,d,std::sqrt(dot(d,d))+.009f,.037f,graphite,.037f);
        prev=next;
    }
}

void SceneRaster::drawGimbal(const Mirror& mirror, bool selected, bool onTrack, bool splitter) {
    const sf::Color enamel{188,208,220}, steel{106,136,156}, body{40,53,71};
    const sf::Color active = selected ? cyan : steel;
    const Vec3 pivot = mirror.center, vertical{0,1,0};
    const Vec3 normal = mirror.normal();
    const Vec3 hinge = unit(cross(vertical, normal));
    const float yaw = radians(mirror.yaw);
    const float plinth = onTrack ? .19f : .03f;
    const Vec3 base{pivot.x,plinth,pivot.z};
    const auto mount = [&](Vec3 low, Vec3 high, sf::Color color) {
        box({pivot+low,pivot+high},color,false,yaw,pivot);
    };
    // The fork turns with yaw. Only the inner optical cartridge follows pitch.
    tube(base+vertical*.066f,vertical,.132f,.50f,body,.481f,0,true);
    tube(base+vertical*.142f,vertical,.026f,.473f,steel,.458f,0,true);
    tube(base+vertical*.165f,vertical,.019f,.451f,active,.444f);
    tube(base+vertical*.217f,vertical,.084f,.438f,enamel,.342f,0,true);
    for (int i = 0; i < 16; ++i) {
        const float angle = 2*pi*i/16;
        const Vec3 radial{std::cos(angle),0,std::sin(angle)};
        const Vec3 dial = base+vertical*.260f;
        line(dial+radial*.286f,dial+radial*.330f,i % 4 == 0 ? active : body);
    }
    const float forkBase = plinth+.255f-pivot.y;
    const float crossbar = std::max(-.80f, forkBase);
    // Compact yoke has a low, open bridge below the optical face.
    mount({-.18f,crossbar,-1.02f},{.17f,crossbar+.14f,1.02f},body);
    if (pivot.y + crossbar > plinth + .26f) {
        const float height = pivot.y + crossbar - (plinth + .25f);
        const auto spindle=base+vertical*.25f;
        tube(spindle+vertical*(height*.5f),vertical,height,.22f,body,.16f,0,true);
        tube(spindle+vertical*.047f,vertical,.094f,.254f,steel,.234f,0,true);
        tube(spindle+vertical*.101f,vertical,.023f,.238f,{247,157,71},.238f,0,true);
        tube(spindle+vertical*(height-.052f),vertical,.105f,.195f,steel,.267f,0,true);
        if(height>.32f) for(int i=0;i<8;++i) {
            const Vec3 spoke{std::cos(i*pi/4),0,std::sin(i*pi/4)};
            const auto a=spindle+vertical*.12f+spoke*.211f;
            const auto b=spindle+vertical*(height-.10f)+spoke*.17f;
            tube((a+b)*.5f,b-a,std::sqrt(dot(b-a,b-a)),.019f,steel,.018f,0,true);
        }
    }
    mount({.17f,crossbar+.026f,-.87f},{.184f,crossbar+.106f,.87f},steel);
    mount({-.195f,crossbar+.026f,-.87f},{-.18f,crossbar+.106f,.87f},steel);
    for (float z : {-1.0f,1.0f}) {
        mount({-.16f,crossbar-.017f,z-.10f},{.125f,crossbar+.148f,z+.10f},enamel);
        mount({-.10f,crossbar+.149f,z-.091f},{.067f,crossbar+.20f,z+.091f},{235,146,56});
        mount({-.14f,crossbar,z-.078f},{.09f,-.06f,z+.078f},steel);
        mount({-.10f,-.25f,z-.116f},{.055f,.20f,z+.116f},enamel);
        mount({-.156f,crossbar+.18f,z-.034f},{-.139f,-.17f,z+.034f},active);
    }
    for (float side : {-1.f,1.f}) {
        tube(pivot+hinge*(.867f*side),hinge,.23f,.112f,body,.112f);
        const Vec3 axis = hinge*side;
        tube(pivot+axis*1.04f,axis,.16f,.237f,steel,.225f,0,true);
        tube(pivot+axis*1.135f,axis,.047f,.223f,active,.205f);
        tube(pivot+axis*1.168f,axis,.039f,.171f,body,.163f,0,true);
        tube(pivot+axis*1.194f,axis,.023f,.14f,{232,150,74},.134f,.104f,true);
        tube(pivot+axis*1.197f,axis,.027f,.083f,steel,.068f,0,true);
        tube(pivot+axis*1.211f,axis,.006f,.038f,body,.038f);
        const auto radial=unit(cross(axis,vertical));
        for(int i=0;i<8;++i) {
            const Vec3 mark=radial*std::cos(i*pi/4)+vertical*std::sin(i*pi/4);
            line(pivot+axis*1.16f+mark*.175f,pivot+axis*1.16f+mark*.204f,body);
        }
    }
    const auto face = mirror.corners();
    opticalFrame(face, normal, enamel, active);
    const float facing = dot(eye-pivot,normal) >= 0 ? 1.0f : -1.0f;
    const Vec3 localUp = unit(cross(normal,hinge));
    const auto facePoint = [&](float u, float v, float offset) {
        return pivot + hinge*u + localUp*v + normal*(offset*facing);
    };
    // A stylized environment map evaluated from the reflected view direction.
    // The rolling highlight follows the actual normal as the mirror tilts.
    const auto coating = [&](Vec3 p) {
        const auto v=unit(eye-p);
        const auto r=normal*(2*dot(v,normal))-v;
        const float grazing=1.f-std::abs(dot(v,normal));
        const float elevation=.5f+.5f*r.y;
        const float band=r.y+.45f*r.x-.25f*r.z;
        const float horizon=1.f/(1.f+100.f*band*band);
        const float strip=1.f/(1.f+260.f*(band-.19f)*(band-.19f));
        const float shine=69.f*grazing*grazing+105.f*strip;
        return sf::Color(byte(4+13*elevation+shine+24*horizon),
                         byte(36+95*elevation+shine+81*horizon),
                         byte(76+115*elevation+shine+78*horizon),
                         splitter?sf::Uint8(126):sf::Uint8(255));
    };
    const int steps=(output || rasterWidth>1200)?16:6;
    for(int j=0;j<steps;++j) for(int i=0;i<steps;++i) {
        const float u=-.72f+1.44f*i/steps, v=-.56f+1.12f*j/steps;
        const float du=1.44f/steps,dv=1.12f/steps;
        const Quad pane{facePoint(u,v,0),facePoint(u+du,v,0),facePoint(u+du,v+dv,0),facePoint(u,v+dv,0)};
        gradient(pane,{coating(pane[0]),coating(pane[1]),coating(pane[2]),coating(pane[3])},!splitter);
    }
    if(splitter) for(float v:{-.4f,.4f}) {
        line(facePoint(-.62f,v,.003f),facePoint(.62f,v,.003f),amber);
    }
    for(float sign:{-1.f,1.f}) {
        // Recessed seam, amber corner clamps and illuminated alignment marks.
        const float v=sign*.626f;
        line(facePoint(-.62f,v,.104f),facePoint(.62f,v,.104f),body);
        for(float u:{-.54f,.54f}) {
            const auto point=facePoint(u,v,.106f);
            const auto offset=hinge*.084f;
            const auto h=localUp*.014f;
            quad({point-offset-h,point+offset-h,point+offset+h,point-offset+h},selected?cyan:amber);
        }
        for(float side:{-1.f,1.f}) {
            auto mark=facePoint(.645f*side,.485f*sign,.005f);
            line(mark,mark-hinge*(side*.126f),{190,250,255,170});
            line(mark,mark-localUp*(sign*.124f),{190,250,255,170});
        }
    }
    gradient({facePoint(-.69f,-.55f,.001f),facePoint(-.39f,-.55f,.001f),
              facePoint(.51f,.55f,.001f),facePoint(.20f,.55f,.001f)},
             {{{191,226,238,8},{191,226,238,28},{202,234,244,12},{202,234,244,70}}},false);
    const auto highlight = selected ? sf::Color(152,234,255,168) : sf::Color(123,174,202,140);
    line(facePoint(-.695f,.538f,.002f),facePoint(.695f,.538f,.002f),highlight);
    line(facePoint(-.695f,-.538f,.002f),facePoint(.695f,-.538f,.002f),{25,57,81,168});
    for (float u : {-.789f,.789f}) {
        for (float v : {-.594f,.594f}) {
            const Vec3 screw = facePoint(u,v,.106f);
            tube(screw, normal*facing, .015f,.025f,steel,.022f);
            line(screw-(hinge+localUp)*.012f + normal*(.008f*facing),
                 screw+(hinge+localUp)*.012f + normal*(.008f*facing),body);
        }
    }
}

void SceneRaster::drawFacility(const Room& room) {
    const auto warm=accents[int(room.scenario)];
    const sf::Color alloy{82,106,128}, dark{28,44,61}, pale{150,175,188};
    const bool openSky=!room.hasWall();
    for (const auto& piece : serviceDeck) {
        box(piece, dark);
        quad(Quad{{{piece.min.x,piece.max.y+.003f,piece.min.z},{piece.max.x,piece.max.y+.003f,piece.min.z},
                   {piece.max.x,piece.max.y+.003f,piece.max.z},{piece.min.x,piece.max.y+.003f,piece.max.z}}},
             pale, true);
        line({piece.min.x,piece.max.y+.01f,piece.max.z},{piece.max.x,piece.max.y+.01f,piece.max.z},warm);
    }
    for (const auto range : {std::array<float,2>{-6.28f,-5.33f}, {-4.27f,3.48f}, {4.55f,6.27f}}) {
        const float width = range[1]-range[0];
        for (int i = 0; i <= 3; ++i) {
            const float x = range[0] + width*i/3.f;
            box({{x-.035f,.54f,-3.73f},{x+.035f,.99f,-3.66f}},alloy);
        }
        for (float y : {.79f,.99f}) tube({range[0]+width*.5f,y,-3.70f},{1,0,0},width,.028f,pale,.028f);
    }
    // Cut away the room's outer shell when the camera is looking in from behind it.
    // It stands outside the simulated room boundary and cannot intercept the optical path.
    if (eye.z > -4.57f) {
        box({{-6.72f,-.32f,-5.04f},{6.73f,.36f,-4.61f}},dark);
        if (!openSky) box({{-6.72f,2.79f,-5.01f},{6.73f,3.07f,-4.61f}},alloy);
        for (int bay = 0; bay < 4; ++bay) {
            const float x = -6.6f + bay*3.31f;
            if (openSky) {
                const float height=room.splitter() ? 3.9f : (room.spectrum()?2.3f:1.55f);
                const float top=height+(bay%2)*.42f;
                box({{x,.35f,-4.99f},{x+.27f,top,-4.62f}},alloy);
                box({{x-.07f,top-.36f,-5.04f},{x+.34f,top+.05f,-4.61f}},dark);
                box({{x-.06f,top-.08f,-5.03f},{x+.33f,top,-4.60f}},warm);
                box({{x+.27f,.36f,-4.97f},{x+3.24f,1.0f,-4.64f}},dark);
                line({x+.32f,.94f,-4.628f},{x+3.19f,.94f,-4.628f},warm,1);
                const Vec3 a{x+.13f,top-.4f,-4.8f},b{x+.96f,.85f,-4.8f};
                tube((a+b)*.5f,a-b,std::sqrt(dot(a-b,a-b)),.078f,pale,.058f);
                if (room.splitter()) {
                    line({x+.135f,1.05f,-4.61f},{x+.135f,top-.42f,-4.61f},warm,1);
                }
                continue;
            }
            box({{x,.35f,-4.99f},{x+.25f,2.92f,-4.61f}},pale);
            box({{x+.25f,.36f,-4.99f},{x+3.22f,1.15f,-4.64f}},alloy);
            box({{x+.25f,2.42f,-4.98f},{x+3.22f,2.82f,-4.64f}},dark);
            box({{x+.25f,1.15f,-4.99f},{x+3.22f,2.42f,-4.67f}}, {32,53,71});
            for (float offset : {.50f, 1.34f, 2.18f, 3.02f}) {
                box({{x+offset,1.15f,-4.68f},{x+offset+.07f,2.42f,-4.62f}},alloy);
            }
            line({x+.37f,2.51f,-4.62f},{x+3.13f,2.51f,-4.62f},cyan,1);
            line({x+.38f,.58f,-4.62f},{x+3.12f,.58f,-4.62f}, {102,154,162});
        }
        box({{6.52f,.33f,-4.99f},{6.72f,openSky?1.79f:2.94f,-4.61f}},pale);
    }
    if (eye.x < 6.5f) {
        box({{6.53f,-.18f,-4.54f},{6.78f,1.32f,4.40f}},dark);
        for (float z : {-4.5f,-2.26f,-.02f,2.22f}) {
            box({{6.53f,1.32f,z},{6.80f,1.61f,z+2.11f}},alloy);
            box({{6.52f,.09f,z},{6.68f,1.49f,z+.13f}},pale);
            line({6.51f,1.26f,z+.25f},{6.51f,1.26f,z+1.83f},cyan,1);
        }
    }

    // Front-side utilities leave the floor and the direct line of sight to the optics open.
    box({{-6.34f,.006f,3.48f},{6.31f,.041f,3.81f}},dark);
    for (float x : {-5.9f,-4.4f,-2.9f,-1.4f,.1f,1.6f,3.1f,4.6f}) {
        box({{x,.022f,3.53f},{x+1.20f,.059f,3.76f}},alloy);
        for (float slot : {.16f,.38f,.60f,.82f,1.04f}) {
            line({x+slot,.061f,3.58f},{x+slot,.061f,3.72f},dark,1);
        }
    }
    for (float x : { -5.99f, -.89f, 3.57f }) {
        line({x,.012f,3.29f},{x+.70f,.012f,3.29f},warm,1);
        line({x,.012f,3.18f},{x+.54f,.012f,3.18f},warm);
    }

    // Recess the joints into a perimeter frame with chamfered cassette covers.
    for (int bay=0;bay<8;++bay) {
        const float x=-5.60f+bay*1.60f;
        enclosure({x,-.119f,4.24f},{.773f,.14f,.195f},.038f,{50,76,108});
        box({{x-.74f,.022f,4.139f},{x+.74f,.037f,4.18f}},{14,29,45});
        for(float offset:{-.63f,.63f}) {
            box({{x+offset-.052f,.022f,4.25f},{x+offset+.052f,.036f,4.36f}},{21,35,55});
        }
        for(int k=0;k<3;++k) {
            const float a=x-.26f+k*.18f;
            line({a,.024f,4.23f},{a+.074f,.024f,4.37f},bay%3==0 ? warm : alloy);
        }
        box({{x-.748f,-.386f,4.477f},{x+.748f,-.316f,4.512f}},{51,80,104});
    }
    if (!room.interlock()) return;
    const auto lo = room.apertureWall[0].min;
    const auto hi = room.apertureWall[1].max;
    for (float sign : {-1.f,1.f}) {
        const float x = sign * (.22f + .012f);
        // The frames stop above the opening and never span the beam aperture.
        for (float z : {-2.9f,-1.4f,.33f,1.2f,2.65f}) {
            line({x,.36f,z},{x,2.39f,z},dark);
        }
        line({x,2.45f,lo.z+.17f},{x,2.45f,hi.z-.17f},dark,1);
        line({x,.20f,lo.z+.17f},{x,.20f,hi.z-.17f},dark,1);
    }
}

void SceneRaster::renderRoom(const Room& room, const Camera& camera, int selected, bool guide) {
    const float a = radians(camera.azimuth), e = radians(camera.elevation);
    Vec3 center{0, .95f, 0};
    if (camera.focus == CameraFocus::Optic) {
        center = room.opticCenter(selected);
        center.y -= .32f;
    } else if (camera.focus == CameraFocus::Emitter) {
        center = room.interlock() && selected == 1 ? room.upperSource : room.source;
        center = center + Vec3{-.46f,-.36f,0};
    }
    eye = center + Vec3{std::cos(e)*std::cos(a), std::sin(e), std::cos(e)*std::sin(a)}*camera.radius;
    forward = unit(center - eye);
    right = unit(cross(forward, {0, 1, 0}));
    up = cross(right, forward);
    zoom = 608.0f * rasterWidth / sceneWidth;
    const bool skyChanged=skyStage!=int(room.scenario);
    drawSky(int(room.scenario));
    if (output) output->begin(backdrop.data(),skyChanged);
    else {
        std::fill(depth.begin(),depth.end(),0.f);
        std::copy(backdrop.begin(),backdrop.end(),pixels.begin());
    }

    const sf::Color ceramic(201,207,207), alloy(111,131,147), carbon(57,70,86);
    box({{-6.50f,-0.30f,-4.60f}, {6.50f,0,4.60f}}, {24,41,61});
    box({{-6.38f,-0.58f,-4.48f}, {6.38f,-0.30f,4.48f}}, {17,25,43});
    for (int x = -6; x < 6; ++x) {
        for (int z = -4; z < 4; ++z) {
            const float a = float(x), b = float(z);
            const Quad tile{{{a+.022f,.001f,b+.022f}, {a+.978f,.001f,b+.022f},
                             {a+.978f,.001f,b+.978f}, {a+.022f,.001f,b+.978f}}};
            quad(tile, (x + z) % 2 ? sf::Color(55,65,84) : sf::Color(60,70,90), true);
            line(tile[0],tile[3],{91,163,195,86});
            line(tile[0],tile[1],{89,149,194,94});
        }
    }
    for (float x : {-5.1f,-2.6f,0.f,2.6f,5.1f}) {
        box({{x-.66f,-.25f,4.575f},{x+.66f,-.09f,4.61f}}, carbon);
        line({x-.45f,-.16f,4.616f},{x+.45f,-.16f,4.616f},{100,218,239});
        box({{x-.66f,-.25f,-4.61f},{x+.66f,-.09f,-4.575f}}, carbon);
        line({x-.45f,-.16f,-4.616f},{x+.45f,-.16f,-4.616f},{100,218,239});
    }
    const auto shadow = [&](Quad silhouette) {
        for (auto& p : silhouette) {
            p.x += .38f * p.y;
            p.z -= .26f * p.y;
            p.y = .006f;
        }
        quad(silhouette, {10,15,28,94}, false, false);
    };
    const auto projectPost = [&](Vec3 head, float width) {
        const Vec3 base{head.x,0,head.z};
        // A short ambient contact shadow seats the pedestal on the deck.
        const sf::Color black{0,5,18,198}, fade{0,5,18,0};
        const Vec3 c=base+Vec3{.043f,.015f,-.033f};
        const auto arc=[&](int j,float k) {
            return c+Vec3{std::cos(j*pi/16)*k,0,std::sin(j*pi/16)*k};
        };
        for(int j=0;j<32;++j) {
            const float r=width*5.5f;
            gradient({arc(j,r),arc(j+1,r),arc(j+1,r+.38f),arc(j,r+.38f)},
                     {black,black,fade,fade},false);
        }
        const Vec3 offset = unit(Vec3{.26f,0,.38f}) * width;
        shadow({base-offset, base+offset, head+offset, head-offset});
    };
    const int mirrorCount = room.mirrorCount();
    const sf::Color accent = accents[int(room.scenario)];
    if (room.scenario==Scenario::Dawn) {
        drawDial(room.mirrors[0].center,2.46f,accent,48);
    } else if (room.scenario==Scenario::Refraction) {
        drawDial(room.prism.center,1.8f,accent,32);
        drawDial(room.prism.center,2.04f,accent,12);
    } else if (room.spectrum()) {
        for (int i=0;i<3;++i) {
            const auto color=bandColor(Band(int(Band::Red)+i));
            drawDial(room.prism.center,1.12f+i*.29f,color,24);
        }
    } else if (room.splitter()) {
        for (const auto& mirror:room.mirrors) drawDial(mirror.center,1.74f,accent,32);
        for (float z:{-.36f,.36f}) line({-3.25f,.021f,z},{1.38f,.021f,z},accent);
    }
    for (const auto& receiver : room.receivers)
        lightPool(receiver.center,receiver.lit ? green : accent,1.12f);
    for (int i=0; i<room.opticCount(); ++i)
        lightPool(room.opticCenter(i),i == selected ? cyan : accent,1.30f);
    lightPool(room.source,room.spectrum() ? ink : amber,1.32f);
    if (room.interlock()) lightPool(room.upperSource,cyan,1.32f);
    for (int i = 0; i < mirrorCount; ++i) {
        const auto& mirror = room.mirrors[i];
        projectPost(mirror.center, .07f);
        shadow(mirror.corners());
    }
    for (const auto& receiver : room.receivers) {
        projectPost(receiver.center, .06f);
        shadow(receiver.corners());
    }
    const auto lo = room.interlock() ? room.apertureWall[0].min : room.wall.min;
    const auto hi = room.interlock() ? room.apertureWall[1].max : room.wall.max;
    if (room.hasWall()) shadow(Quad{{{lo.x,0,lo.z}, {lo.x,0,hi.z}, {hi.x,hi.y,hi.z}, {hi.x,hi.y,lo.z}}});
    drawFacility(room);
    if (room.interlock()) {
        for (const auto& piece : room.apertureWall) box(piece, {140,153,174}, true);
        const Box sill = room.apertureWall[2];
        const Box lintel = room.apertureWall[3];
        for (float x : {lo.x - .008f, hi.x + .008f}) {
            const Quad rim{{{x,sill.max.y,sill.min.z},{x,lintel.min.y,sill.min.z},
                            {x,lintel.min.y,sill.max.z},{x,sill.max.y,sill.max.z}}};
            for (int i = 0; i < 4; ++i) line(rim[i], rim[(i+1)%4], amber, 1);
        }
        for (float z : {room.source.z - .22f, room.source.z + .22f}) {
            box({{Track::minX-.36f,.015f,z-.046f},{Track::maxX+.36f,.095f,z+.046f}}, alloy);
            line({Track::minX,.10f,z},{Track::maxX,.10f,z}, amber);
        }
        const auto center = room.mirrors[0].center;
        box({{center.x-.29f,.095f,center.z-.32f},{center.x+.29f,.19f,center.z+.32f}}, alloy);
    } else if (room.hasWall()) {
        box(room.wall, {145,156,168}, true);
        for (float y : {0.20f, 1.24f, 2.46f, 3.56f}) {
            box({{lo.x-.025f,y,lo.z},{hi.x+.025f,y+.09f,hi.z+.025f}}, carbon);
        }
    }
    if (room.hasWall()) for (float z : {lo.z+.12f, hi.z-.12f}) {
        line({hi.x+.033f,.34f,z},{hi.x+.033f,hi.y-.27f,z},amber, 1);
        line({lo.x-.033f,.34f,z},{lo.x-.033f,hi.y-.27f,z},amber, 1);
    }
    if(room.hasWall()) {
        const float span=hi.z-lo.z;
        const int bays=room.interlock()?6:3;
        for(float sign:{-1.f,1.f}) {
            const float x=(sign<0?lo.x:hi.x)+sign*.012f;
            auto stripe=[&](float y0,float y1,float z0,float z1,sf::Color c) {
                box({{x-.011f,y0,z0},{x+.011f,y1,z1}},c);
            };
            stripe(.024f,.25f,lo.z,hi.z,carbon);
            stripe(hi.y-.28f,hi.y-.08f,lo.z,hi.z,carbon);
            for(int j=0;j<bays;++j) {
                const float a=lo.z+span*j/bays,b=lo.z+span*(j+1)/bays;
                stripe(hi.y-.227f,hi.y-.185f,a+.11f,b-.11f,cyan);
                stripe(.061f,.14f,a+.09f,b-.09f,alloy);
                const float side=x+sign*.019f;
                if(!room.interlock() || a<.56f || a>1.07f)
                    line({side,.26f,a+.04f},{side,hi.y-.28f,a+.04f},carbon);
                for(int slot=0;slot<4;++slot) {
                    const float y=hi.y-.5f-slot*.079f;
                    stripe(y,y+.036f,a+.17f,b-.17f,carbon);
                }
            }
        }
    }
    const Quad boundary{{{-6.5f,0.02f,-4.6f},{6.5f,0.02f,-4.6f},{6.5f,0.02f,4.6f},{-6.5f,0.02f,4.6f}}};
    for (int i = 0; i < 4; ++i) line(boundary[i], boundary[(i+1)%4], accent);

    const Vec3 horizontal{1,0,0}, vertical{0,1,0};
    const auto stand = [&](Vec3 base, float height, sf::Color signal) {
        height=std::max(.34f,height);
        const auto collar=[&](float y,float len,float low,float high,sf::Color material) {
            tube(base+vertical*y,vertical,len,low,material,high,0,true);
        };
        collar(.052f,.104f,.364f,.349f,carbon);
        collar(.123f,.039f,.34f,.32f,signal);
        collar(.188f,.09f,.31f,.218f,ceramic);
        collar(.24f,.048f,.212f,.187f,alloy);
        collar(.296f,.064f,.192f,.15f,carbon);
        collar(.32f+(height-.32f)*.5f,height-.32f,.123f,.085f,alloy);
        collar(height-.082f,.161f,.118f,.165f,carbon);
        collar(height-.152f,.033f,.132f,.132f,signal);
        if(height>.68f) {
            for(int j=0;j<3;++j) {
                const Vec3 radial{std::cos(2*j*pi/3),0,std::sin(2*j*pi/3)};
                const auto low=base+vertical*.235f+radial*.172f;
                const auto high=base+vertical*(height-.157f)+radial*.098f;
                const auto axis=high-low;
                tube((low+high)*.5f,axis,std::sqrt(dot(axis,axis)),.027f,carbon,.024f);
                line(low+radial*.027f,high+radial*.025f,signal);
            }
            collar(.39f,.05f,.166f,.158f,alloy);
        }
    };
    drawEmitter(room.source,room.spectrum() ? ink : amber,false);
    if (room.interlock()) drawEmitter(room.upperSource,cyan,true);
    if (room.hasPrism()) {
        const Vec3 p = room.prism.center;
        const auto corners = room.prism.vertices();
        stand({p.x-.68f,0,p.z}, p.y-.04f,cyan);
        tube(p-horizontal*.69f,horizontal,.19f,1.01f,room.isPrism(selected) ? cyan : alloy, .94f,.88f);
        for (const auto& face : Prism::triangles) {
            const Vec3 a = corners[face[0]], b = corners[face[1]], c = corners[face[2]];
            sf::Color glass = shade({115,215,251}, unit(cross(b-a,c-a)));
            glass.a = 60;
            triangle(a,b,c,glass,false,false);
        }
        for (const auto& edge : Prism::edges) line(corners[edge[0]],corners[edge[1]],cyan,1);
    }
    // The inset sits slightly in front of its base so the two surfaces do not
    // compete for the same depth value as the camera orbits.
    const auto inset = [&](Quad face, Vec3 position, Vec3 normal, sf::Color color) {
        const float side = dot(eye - position, normal) >= 0 ? 1.0f : -1.0f;
        for (auto& corner : face) corner = corner + normal * (side * 0.004f);
        quad(face, color);
    };
    for (int i = 0; i < mirrorCount; ++i) {
        drawGimbal(room.mirrors[i], selected == i, room.interlock(),room.splitter() && i==0);
    }
    for (int i = 0; i < 2; ++i) {
        const auto& receiver = room.receivers[i];
        const Vec3 p = receiver.center;
        stand({p.x,0,p.z}, p.y - .34f,receiver.lit ? green : alloy);
        const auto face = receiver.corners();
        quad(face, receiver.lit ? sf::Color(42,143,119) : sf::Color(42,66,83));
        const auto channelColor = room.spectrum() ? bandColor(room.filter(i)) : (i == 0 ? amber : cyan);
        opticalFrame(face, receiver.normal, room.spectrum() ? channelColor : ceramic, receiver.lit ? green : channelColor);
        inset(receiver.corners(.25f), p, receiver.normal,
              receiver.lit ? green : channelColor);
        inset(receiver.corners(.07f), p, receiver.normal * 2,
              receiver.lit ? sf::Color(227,255,242) : sf::Color(137,176,184));
        const auto led=receiver.lit ? green : channelColor;
        const auto n=receiver.normal*(dot(eye-p,receiver.normal)>0 ? 1.f : -1.f);
        // Leave the centre clear for the beam to reach the receiver plane.
        tube(p+n*.03f,n,.038f,.359f,carbon,.346f,.306f,true);
        tube(p+n*.046f,n,.022f,.31f,led,.305f,.285f,true);
        tube(p+n*.03f,n,.035f,.283f,alloy,.276f,.248f,true);
        const auto u=unit(face[1]-face[0]), v=unit(face[3]-face[0]);
        const auto dial=[&](float a,float r) {
            return p+n*.063f+u*(r*std::cos(a))+v*(r*std::sin(a));
        };
        for(int j=0;j<12;++j) {
            const auto a=j*pi/6;
            line(dial(a,.304f),dial(a,.347f),j%3 ? led : ink);
        }
        for(const auto& corner:face) {
            const auto center=p+(corner-p)*.825f+n*.021f;
            tube(center,n,.03f,.026f,led,.025f);
        }
        for (int j = 0; j < 4; ++j) line(face[j], face[(j+1)%4], receiver.lit ? green : muted);
    }

    const bool open = room.progress() == static_cast<int>(room.receivers.size());
    const float gateYaw = radians(room.interlock() ? 105.0f : (room.spectrum() ? 65.f : 124.0f));
    const Vec3 gatePivot{5.56f, 0, 0};
    const Vec3 gateShift = room.interlock() ? Vec3{0,0,1.25f} :
        (room.spectrum() ? Vec3{.22f,0,-2.65f}:Vec3{.22f,0,-.1f});
    const auto gateBox = [&](Box shape, sf::Color color) {
        box({shape.min + gateShift, shape.max + gateShift}, color, false, gateYaw, gatePivot + gateShift);
    };
    const sf::Color lock=open ? green : sf::Color(255,167,74);
    // A portal with separate door leaves, roller housings and two status lamps.
    for(float s:{-1.f,1.f}) {
        const float z=.925f*s;
        gateBox({{5.422f,0,z-.131f},{5.73f,2.77f,z+.131f}},carbon);
        gateBox({{5.379f,.13f,z-.082f},{5.767f,2.53f,z+.082f}},alloy);
        gateBox({{5.358f,.43f,z-.026f},{5.781f,2.23f,z+.026f}},lock);
        gateBox({{5.315f,.018f,z-.181f},{5.812f,.35f,z+.181f}},carbon);
        gateBox({{5.336f,.359f,z-.141f},{5.792f,.399f,z+.141f}},ceramic);
        gateBox({{5.317f,2.28f,z-.171f},{5.819f,2.79f,z+.171f}},carbon);
        for(int j=0;j<3;++j) {
            const float y=2.34f+j*.094f;
            gateBox({{5.307f,y,z-.092f},{5.829f,y+.042f,z+.092f}},alloy);
        }
    }
    gateBox({{5.386f,2.60f,-.88f},{5.772f,2.88f,.88f}},carbon);
    gateBox({{5.388f,2.88f,-.738f},{5.773f,2.943f,.738f}},alloy);
    gateBox({{5.368f,2.647f,-.656f},{5.79f,2.712f,.656f}},lock);
    for(int j=0;j<2;++j) {
        const float z=j?.35f:-.35f;
        gateBox({{5.355f,2.763f,z-.215f},{5.81f,2.825f,z+.215f}},
                room.receivers[j].lit?green:sf::Color{92,103,129});
    }
    const float eased = gateMotion * gateMotion * (3.0f - 2.0f * gateMotion);
    const float gap = 0.025f + 0.635f * eased;
    gateBox({{5.56f,0,-0.83f},{5.64f,2.60f,-gap}}, {86,95,129});
    gateBox({{5.56f,0,gap},{5.64f,2.60f,0.80f}}, {86,95,129});
    for(float s:{-1.f,1.f}) {
        const float z=(gap+.038f)*s;
        gateBox({{5.55f,.04f,z-.029f},{5.66f,2.57f,z+.029f}},lock);
        for(float y:{.39f,2.19f}) {
            const float end=.799f*s;
            gateBox({{5.54f,y,std::min(z,end)},{5.67f,y+.086f,std::max(z,end)}},carbon);
        }
    }
    gateBox({{5.51f,0,-1.02f},{5.67f,.06f,.98f}}, open ? green : sf::Color(122,111,154));
    for (float z : {-gap - .04f, gap + .04f}) {
        line(rotateAroundY({5.65f,.12f,z}, gatePivot, gateYaw) + gateShift,
             rotateAroundY({5.65f,2.51f,z}, gatePivot, gateYaw) + gateShift, open ? green : accent);
    }

    {
        for (int i = 0; i < 2; ++i) {
            const auto& receiver = room.receivers[i];
            const Vec3 p = receiver.center;
            const sf::Color color = receiver.lit ? (i == 0 ? amber : cyan) : sf::Color(86,91,108);
            const Vec3 leg{p.x,.041f,p.z};
            const Vec3 bend{5.56f + i*.18f,.041f,p.z};
            const Vec3 gate{5.56f,.041f, gateShift.z - i*.17f};
            const Vec3 terminal{bend.x,.041f, gate.z};
            line(p - Vec3{0,.43f,0}, leg, color, 1);
            line(leg,bend,color,1);
            line(bend,terminal,color,1);
            line(terminal,gate,color,1);
        }
    }
    if (guide && !open) drawGuide(room,selected);
    drawBeam(room.beam);
    flare(room.source,room.spectrum()?ink:amber,12);
    if (room.interlock()) flare(room.upperSource,cyan,12);
    for (const auto& segment:room.beam) {
        if (segment.endSurface==Surface::Room) continue;
        flare(segment.end,bandColor(segment.band),segment.endSurface==Surface::Receiver?17.f:8.f);
    }
    for (const auto& receiver:room.receivers) {
        if (receiver.lit) flare(receiver.center,green,22);
    }
}

void View::text(sf::RenderTarget& target, const std::string& content, float x, float y,
                unsigned size, sf::Color color, bool bold) {
    if (!fontReady) return;
    const unsigned scale = target.getViewport(target.getView()).width > 2520 ? 3u : 2u;
    sf::Text text(sf::String::fromUtf8(content.begin(), content.end()), font, size * scale);
    text.setScale(1.f/scale,1.f/scale);
    text.setPosition(x,y);
    text.setFillColor(color);
    if (bold) text.setStyle(sf::Text::Bold);
    target.draw(text);
}

void View::label(sf::RenderTarget& target, Vec3 point, Vec3 anchor, const char* content, sf::Color color) {
    const auto p = project(point);
    const float x = p.x * sceneWidth / rasterWidth + sceneLeft;
    const float y = p.y * sceneHeight / rasterHeight + sceneTop;
    if (!p.inverseDepth || x < sceneLeft + 25 || x > sceneLeft + sceneWidth - 25 ||
        y < sceneTop + 55 || y > sceneTop + sceneHeight - 28) return;
    const auto a = project(anchor);
    if (a.inverseDepth && a.x >= 0 && a.x < rasterWidth && a.y >= 0 && a.y < rasterHeight) {
        if (hidden(a,.0015f)) return;
    }
    rounded(target, {x - 18, y - 11, 36, 23}, 6, {18,20,35,242}, {color.r,color.g,color.b,110});
    centeredText(target, content, {x - 18, y - 11, 36, 23}, 13, color, true);
}

void View::centeredText(sf::RenderTarget& target, const std::string& content, sf::FloatRect rect,
                        unsigned size, sf::Color color, bool bold) {
    if (!fontReady) return;
    const unsigned scale = target.getViewport(target.getView()).width > 2520 ? 3u : 2u;
    sf::Text label(sf::String::fromUtf8(content.begin(), content.end()), font, size * scale);
    label.setScale(1.f/scale,1.f/scale);
    if (bold) label.setStyle(sf::Text::Bold);
    const auto bounds = label.getGlobalBounds();
    label.setPosition(rect.left + (rect.width - bounds.width) * .5f - bounds.left,
                      rect.top + (rect.height - bounds.height) * .5f - bounds.top);
    label.setFillColor(color);
    target.draw(label);
}

void View::resetAnimation() {
    lastSelection = -1;
    gateMotion = 0.0f;
    beamTravel = 0.0f;
}


void SceneRaster::drawDial(Vec3 center, float radius, sf::Color color, int divisions) {
    center.y=.012f;
    auto at=[&](float angle,float r) {return center+Vec3{r*std::cos(angle),0,r*std::sin(angle)};};
    for (int i=0;i<96;++i) {
        const float a=2*pi*i/96, b=2*pi*(i+1)/96;
        const sf::Color stroke{color.r,color.g,color.b,122};
        if (i%24<21) line(at(a,radius),at(b,radius),stroke);
        if (i%24<5) line(at(a,radius+.07f),at(b,radius+.07f),stroke,1);
    }
    for (int i=0;i<divisions;++i) {
        const float a=2*pi*i/divisions;
        line(at(a,radius-.16f),at(a,radius-(i%4==0?.02f:.10f)),color);
    }
}

void SceneRaster::flare(Vec3 center, sf::Color color, float size) {
    const auto p=project(center);
    if (!p.inverseDepth || p.x<0 || p.y<0 || p.x>=rasterWidth || p.y>=rasterHeight) return;
    if (hidden(p,.00055f)) return;
    if (output) {
        output->glow(p,size*rasterWidth/sceneWidth,color);
        return;
    }
    const int radius=int(size*rasterWidth/sceneWidth);
    for (int y=std::max(0,int(p.y)-radius);y<std::min(rasterHeight,int(p.y)+radius);++y) {
        for (int x=std::max(0,int(p.x)-radius);x<std::min(rasterWidth,int(p.x)+radius);++x) {
            const float dx=x-p.x,dy=y-p.y;
            const float r2=(dx*dx+dy*dy)/(radius*radius);
            if (r2>=1) continue;
            const float f=.88f*(1-r2)/(1+18*r2);
            auto* c=pixels.data()+4*(y*rasterWidth+x);
            c[0]=sf::Uint8(std::min(255.f,c[0]+f*color.r));
            c[1]=sf::Uint8(std::min(255.f,c[1]+f*color.g));
            c[2]=sf::Uint8(std::min(255.f,c[2]+f*color.b));
        }
    }
}

void SceneRaster::lightPool(Vec3 position, sf::Color color, float size) {
    position.y = .009f;
    auto edge = color;
    edge.a = 0;
    color.a = 96;
    const sf::Color rim{color.r,color.g,color.b,18};
    const auto radial = [&](float angle) {
        return Vec3{std::cos(angle)*size,0,std::sin(angle)*size};
    };
    const sf::Color falloff[] = {rim,rim};
    for (int i=0; i<24; ++i) {
        const auto a = radial(i*pi/12), b = radial((i+1)*pi/12);
        const auto p = position+a*.53f, q = position+b*.53f;
        triangle(position,p,q,color,false,false,falloff);
        gradient({p,position+a,position+b,q},{rim,edge,edge,rim},false);
        if (i%6 != 5) line(p,q,{color.r,color.g,color.b,164});
    }
}

void SceneRaster::drawGuide(const Room& room, int selected) {
    const Room solution = room.solution();
    const sf::Color ghost{110,255,211,83};
    for (const auto& path : solution.beam) {
        const auto delta = path.end-path.start;
        const float length = std::sqrt(dot(delta,delta));
        if (length <= .001f) continue;
        for (float d=0; d<length; d+=.28f) {
            line(path.start+delta*(d/length),path.start+delta*std::min(1.f,(d+.13f)/length),
                 {138,255,213,152},1);
        }
    }
    if (room.isPrism(selected)) {
        const auto corners = solution.prism.vertices();
        for (const auto& face:Prism::triangles)
            triangle(corners[face[0]],corners[face[1]],corners[face[2]],ghost,false,false);
        for (const auto& edge:Prism::edges) line(corners[edge[0]],corners[edge[1]],green,1);
    } else {
        const auto outline = solution.mirrors[selected].corners();
        quad(outline,ghost,false,false);
        for (int i=0; i<4; ++i) line(outline[i],outline[(i+1)%4],green,1);
    }
}

void SceneRaster::drawBeam(const std::vector<Segment>& rays) {
    // Walk perpendicular to the screen-space beam. Each pixel gets one soft halo sample.
    const float scale = float(rasterWidth)/sceneWidth;
    const int half = int(std::ceil(10.f*scale));
    for (const auto& segment : rays) {
        Vec3 a=segment.start,b=segment.end;
        if(!clipFront(a,b)) continue;
        const auto p=project(a), q=project(b);
        if (!p.inverseDepth || !q.inverseDepth) continue;
        const float dx=q.x-p.x, dy=q.y-p.y;
        if (output) {
            output->beam(p,q,scale,bandColor(segment.band),segment.band>=Band::Red);
            continue;
        }
        const bool horizontal=std::abs(dx)>=std::abs(dy);
        const float major=horizontal ? p.x:p.y, minor=horizontal ? p.y:p.x;
        const float advance=horizontal ? dx:dy, across=horizontal ? dy:dx;
        const float slope=std::abs(advance)<.001f ? 0.f : across/advance;
        const float stretch=1.f/std::sqrt(1.f+slope*slope);
        const int stop = horizontal ? rasterWidth:rasterHeight;
        const int from=std::max(0,int(std::floor(std::min(major,major+advance))));
        const int to=std::min(stop-1,int(std::ceil(std::max(major,major+advance))));
        const auto tint = bandColor(segment.band);
        const bool spectral = segment.band >= Band::Red;
        for (int i=from; i<=to; ++i) {
            const float t=std::abs(advance)<.001f ? 0.f : std::clamp((i+.5f-major)/advance,0.f,1.f);
            const float center = minor+across*t;
            const float z = p.inverseDepth + t*(q.inverseDepth-p.inverseDepth)+.00009f;
            for (int j=int(center)-half; j<=int(center)+half; ++j) {
                const float d = std::abs(j+.5f-center)*stretch/scale;
                const float glow = std::max(0.f,1.f-.12f*d);
                const float halo = glow*glow;
                const float core = std::clamp(1.7f-d,0.f,1.f);
                const float white = core*(spectral ? .28f:.86f);
                const auto mix = [white](int c) {return sf::Uint8(c+(255-c)*white);};
                const auto alpha=sf::Uint8(255.f*std::max(core,halo*halo*.92f));
                if (alpha) pixel(horizontal?i:j,horizontal?j:i,z,
                                 {mix(tint.r),mix(tint.g),mix(tint.b),alpha},false);
            }
        }
    }
}

void View::drawPulses(sf::RenderTarget& target, const std::vector<Segment>& rays,bool wide) {
    std::array<float,3> distance{};
    for (const auto& path : rays) {
        const auto delta = path.end-path.start;
        const float length = std::sqrt(dot(delta,delta));
        auto& offset = distance[path.channel];
        for (float d=std::fmod(beamTravel+3.2f-std::fmod(offset,3.2f),3.2f); d<length; d+=3.2f) {
            const auto p=project(path.start+delta*(d/length));
            if (p.inverseDepth<=0 || p.x<6 || p.y<6 || p.x>=rasterWidth-6 || p.y>=rasterHeight-6) continue;
            if (hidden(p,.00015f)) continue;
            const float x=wide?p.x*windowWidth/rasterWidth:sceneLeft+p.x*sceneWidth/rasterWidth;
            const float y=wide?p.y*windowHeight/rasterHeight:sceneTop+p.y*sceneHeight/rasterHeight;
            const auto tint=bandColor(path.band);
            dotMark(target,x,y,4,{tint.r,tint.g,tint.b,68});
            dotMark(target,x,y,1.6f,{255,255,244});
        }
        offset += length;
    }
}

int View::pick(const Room& room, sf::Vector2f mouse) const {
    if (lastSelection < 0 || lastScenario != room.scenario) return -1;
    int picked=-1;
    float nearest=1;
    for (int i=0; i<room.opticCount(); ++i) {
        const auto p=project(room.opticCenter(i));
        if (p.inverseDepth<=0) continue;
        const float x=sceneLeft+p.x*sceneWidth/rasterWidth, y=sceneTop+p.y*sceneHeight/rasterHeight;
        const auto tag=project(room.opticCenter(i)+Vec3{0,room.isPrism(i)?1.1f:.9f,0});
        if (tag.inverseDepth>0 && std::abs(mouse.x-sceneLeft-tag.x*sceneWidth/rasterWidth)<=19 &&
            std::abs(mouse.y-sceneTop-tag.y*sceneHeight/rasterHeight)<=13) return i;
        const float radius=std::max(32.f,608.f*p.inverseDepth*(room.isPrism(i)?1.06f:1.15f));
        const float d=((mouse.x-x)*(mouse.x-x)+(mouse.y-y)*(mouse.y-y))/(radius*radius);
        if (d < nearest) { nearest=d; picked=i; }
    }
    return picked;
}

void View::cover(sf::RenderTarget& target, int opacity) {
    target.clear(night);
    const auto size=coverArt.getSize();
    if (size.x && size.y) {
        const float scale=std::max(float(windowWidth)/size.x,float(windowHeight)/size.y);
        sf::Sprite art(coverArt);
        art.setScale(scale,scale);
        art.setPosition((windowWidth-size.x*scale)/2,(windowHeight-size.y*scale)/2);
        art.setColor({255,255,255,sf::Uint8(opacity)});
        target.draw(art);
    }
    const float time=animation.getElapsedTime().asSeconds();
    for (int i=0; i<50; ++i) {
        const float x=385.f+std::fmod(i*123.27f+time*(2+i%4),805.f);
        const float y=640.f-std::fmod(i*63.77f+time*(4+i%5),618.f);
        const auto alpha=sf::Uint8(56.f+48.f*std::sin(i*2.f+time));
        dotMark(target,x,y,i%4==0?1.53f:.83f,{255,216,155,alpha});
    }
}

void View::button(sf::RenderTarget& target, sf::IntRect bounds, const std::string& name,
                  bool primary, bool selected) {
    const bool hover=bounds.contains(pointer);
    const sf::FloatRect rect(bounds);
    const auto fill=primary ? (hover ? sf::Color{255,223,165}:amber) :
        (selected ? sf::Color{31,69,79} : (hover ? sf::Color{40,61,77} : sf::Color{19,34,49,244}));
    rounded(target,rect,6,fill,primary ? fill : (selected ? cyan : (hover ? muted:border)));
    centeredText(target,name,rect,bounds.height>=44 ? 18 : 14,primary ? night : (selected ? cyan:ink),primary);
}

void View::drawEnding(sf::RenderTarget& target, const Session& session, sf::Vector2i mouse, float seconds) {
    pointer=mouse;
    cover(target,205);
    const float progress=std::min(1.f,seconds*.62f);
    const sf::Vector2f beacon{717,309};
    for (int i=0;i<3;++i) {
        const float phase=std::fmod(seconds*.24f+i/3.f,1.f);
        const float r=phase*248;
        sf::CircleShape pulse(r,96);
        pulse.setPosition(beacon.x-r,beacon.y-r);
        pulse.setFillColor(sf::Color::Transparent);
        pulse.setOutlineThickness(1.1f);
        pulse.setOutlineColor({255,214,154,sf::Uint8(130*(1-phase))});
        target.draw(pulse);
    }
    panel(target,68,124,42,2,amber);
    text(target,"06   /   06",123,112,17,amber);
    text(target,u8"长夜复明",64,157,59,ink,true);
    text(target,u8"六座舱室已接通。",68,269,22,amber);
    text(target,u8"穿过漫长的黑夜，第一束光抵达了星海。",68,320,16,ink);
    int best=0;
    for (int i=0;i<6;++i) {
        best+=session.progress.best[i];
        panel(target,68+i*52.f,403,46,3,progress*6>i ? amber:border);
    }
    text(target,u8"各舱最佳用时合计    "+clockText(best),68,430,16,muted);
    button(target,endingButton,u8"返回主菜单     →",true);
}

#include "Station.inl"

void View::drawMenu(sf::RenderTarget& target, const Session& session, sf::Vector2i mouse) {
    pointer=mouse;
    cover(target,255);
    const int done=session.progress.completed();
    panel(target,68,118,36,2,amber);
    text(target,"N I G H T F A L L    /    O B S E R V A T O R Y",119,108,13,amber);
    text(target,u8"光线密室",62,132,74,ink,true);
    text(target,u8"长 夜 复 明",68,237,30,amber);
    text(target,u8"最后一座观测站，熄灯已久。",69,314,18,ink);
    text(target,u8"穿过三座舱室，让主塔重新向星空发出信号。",69,348,16,muted);
    button(target,voyageButton,u8"三舱联动    /    X",true);
    button(target,enterButton,session.inProgress?u8"继续六关挑战":u8"六关挑战    /    Enter");
    button(target,selectButton,u8"章节选择");
    text(target,std::to_string(done)+" / 6",317,486,15,muted);
    button(target,menuSound,session.progress.sound ? u8"音效  开" : u8"音效  关");
    text(target,u8"X  三舱联动     Enter  六关挑战     Esc  退出",68,637,13,muted);
}

void View::preparePreview() {
    if (previewsReady>=int(campaign.size())) return;
    // Build just one thumbnail per frame, with the same models and optics used in play.
    const int i=previewsReady++;
    SceneRaster thumb;
    thumb.deckArt=deckArt;
    thumb.resizeBuffers(812,502);
    const Room room=Room(campaign[i]).solution();
    auto camera=defaultCamera(room);
    if (room.scenario!=Scenario::Relay) camera.radius-=1.2f;
    thumb.renderRoom(room,camera,0);
    auto& preview=previews[i];
    if (preview.create(thumb.rasterWidth,thumb.rasterHeight)) {
        preview.update(thumb.pixels.data());
        preview.setSmooth(true);
    }
    lastSelection=-1;
}

void View::drawChapters(sf::RenderTarget& target, const Session& session, sf::Vector2i mouse, int focus) {
    pointer=mouse;
    cover(target,49);
    preparePreview();
    button(target,backButton,u8"←  返回");
    text(target,u8"选择舱室",191,29,32,ink,true);
    const auto& progress=session.progress;
    text(target,u8"已复明   "+std::to_string(progress.completed())+" / 6",1004,43,17,amber);
    for (int i=0;i<6;++i) {
        const auto bounds=chapterRect(i);
        const bool hot=bounds.contains(mouse) || focus==i;
        const float x=float(bounds.left), y=float(bounds.top);
        const auto accent=accents[i];
        rounded(target,sf::FloatRect(bounds),9,card,hot?accent:border);
        if (i<previewsReady && previews[i].getSize().x) {
            const auto size=previews[i].getSize();
            const int height=int(size.x*147.f/340.f);
            sf::Sprite thumbnail(previews[i],{0,(int(size.y)-height)/2,int(size.x),height});
            thumbnail.setScale(340.f/size.x,147.f/height);
            thumbnail.setPosition(x+4,y+4);
            if (!hot) thumbnail.setColor({202,213,222});
            target.draw(thumbnail);
        }
        rounded(target,{x+15,y+14,38,26},4,{10,21,32,236});
        centeredText(target,"0"+std::to_string(i+1),{x+15,y+14,38,26},14,accent,true);
        if (progress.best[i]) {
            rounded(target,{x+231,y+14,101,26},4,{14,47,47,245});
            centeredText(target,u8"完成  "+clockText(progress.best[i]),{x+231,y+14,101,26},13,green);
        }
        panel(target,x+4,y+151,340,hot?3.f:1.f,hot?accent:border);
        text(target,chapters[i].name,x+18,y+161,23,ink,true);
        text(target,chapters[i].device,x+19,y+198,14,accent);
        text(target,u8"→",x+294,y+170,26,hot?accent:muted);
    }
    text(target,u8"选择任意舱室进入     /     方向键选择     Enter 确认     Esc 返回",58,632,15,muted);
}

void View::draw(sf::RenderTarget& target, const Room& room, const Camera& camera, const Session& session,
                float seconds, sf::Vector2i mouse) {
    pointer=mouse;
    stationCached=false;
    fitCanvas(target);
    const int index=int(room.scenario), selected=session.selected;
    const auto& chapter=chapters[index];
    const auto accent=accents[index];
    const bool prism=room.isPrism(selected);
    const bool open=room.progress()==2;
    const float elapsed=std::clamp(seconds,0.f,.1f), oldGate=gateMotion;
    gateMotion=std::clamp(gateMotion+(open?elapsed/.65f:-elapsed/.38f),0.f,1.f);
    beamTravel=std::fmod(beamTravel+elapsed*3.7f,3.2f);
    // Only the pulses and interface animate while the mechanism is stationary.
    bool dirty=lastSelection!=selected || lastScenario!=room.scenario || lastGuide!=session.hints ||
        oldGate!=gateMotion || lastProgress!=room.progress() || lastRoll!=room.prism.roll ||
        lastFilter!=room.filtersSwapped || lastCamera.focus!=camera.focus ||
        lastCamera.azimuth!=camera.azimuth || lastCamera.elevation!=camera.elevation || lastCamera.radius!=camera.radius;
    for (int i=0;i<room.mirrorCount();++i) {
        const auto& a=lastMirrors[i];
        const auto& b=room.mirrors[i];
        dirty=dirty || a.center.x!=b.center.x || a.yaw!=b.yaw || a.pitch!=b.pitch;
    }
    if (dirty) {
        renderRoom(room,camera,selected,session.hints);
        if(output) output->finish();
        else texture.update(pixels.data());
        lastSelection=selected;
        lastScenario=room.scenario;
        lastGuide=session.hints;
        lastProgress=room.progress();
        lastRoll=room.prism.roll;
        lastFilter=room.filtersSwapped;
        lastCamera=camera;
        lastMirrors=room.mirrors;
    }

    target.clear(night);
    panel(target,0,0,windowWidth,85,{12,25,37});
    panel(target,0,85,windowWidth,1,border);
    button(target,chaptersButton,u8"‹  选关");
    text(target,"0"+std::to_string(index+1),151,21,29,accent,true);
    panel(target,206,29,2,28,border);
    text(target,chapter.name,229,21,28,ink,true);
    text(target,chapter.device,313,34,15,muted);
    text(target,clockText(session.finished ? session.seconds() : int(session.elapsed)),770,32,16,muted);
    button(target,soundButton,session.progress.sound ? u8"音效  开":u8"音效  关");
    if (!session.finished) button(target,hintButton,session.reviewing ? u8"结算  H" :
        (session.hints ? u8"收起  H":u8"提示  H"),false,session.hints && !session.reviewing);
    button(target,resetButton,u8"重置  R");

    panel(target,sceneLeft-1,sceneTop-1,sceneWidth+2,sceneHeight+2,border);
    const auto& display = output ? output->image() : texture;
    sf::Sprite scene(display);
    scene.setPosition(sceneLeft,sceneTop);
    scene.setScale(float(sceneWidth)/display.getSize().x,float(sceneHeight)/display.getSize().y);
    target.draw(scene);
    drawPulses(target,room.beam);
    for (int i=0;i<room.opticCount();++i) {
        const auto p=room.opticCenter(i);
        const char* name=room.isPrism(i)?"P1":(i==0 ? (room.splitter()?"S1":"M1") : "M2");
        label(target,p+Vec3{0,room.isPrism(i)?1.10f:.9f,0},p+Vec3{0,.40f,0},name,i==selected?cyan:ink);
    }
    for (int i=0;i<2;++i) {
        const auto& rx=room.receivers[i];
        label(target,rx.center+Vec3{0,.84f,0},rx.center+Vec3{0,.40f,0},i==0?"A":"B",
              rx.lit?green:(room.spectrum()?bandColor(room.filter(i)):ink));
    }
    button(target,inspectButton,camera.focus==CameraFocus::Overview ? u8"近看  I":
            (camera.focus==CameraFocus::Optic?u8"看光源  I":u8"全景  I"),false,camera.focus!=CameraFocus::Overview);
    button(target,cameraButton,u8"复位视角");
    const bool blocked=std::any_of(room.beam.begin(),room.beam.end(),[](const Segment& s){
        return s.endSurface==Surface::Wall;
    });
    const char* state=open ? (gateMotion<1 ? u8"舱门开启中":u8"舱门已开启") :
        (blocked ? u8"光束被遮挡" : (room.progress() ? u8"一路已接通" : u8"等待对准"));
    rounded(target,{40,121,145,32},6,{10,23,34,230},border);
    dotMark(target,56,137,4,open?green:accent);
    text(target,state,70,127,14,open?green:ink);
    if (session.hints && !open) {
        rounded(target,{40,558,264,32},5,{13,38,43,235});
        text(target,u8"虚影为目标姿态，虚线为参考光路",52,564,14,green);
    }

    rounded(target,{854,106,322,502},9,card,border);
    panel(target,876,129,22,2,accent);
    text(target,session.finished?u8"舱室已复明":u8"本舱任务",908,118,15,accent,true);
    text(target,chapter.mission,876,151,15,ink);
    for (int i=0;i<2;++i) {
        const float x=876+145.f*i;
        const bool lit=room.receivers[i].lit;
        const auto tint=room.spectrum()?bandColor(room.filter(i)):(i==0?amber:cyan);
        rounded(target,{x,193,135,44},5,lit?sf::Color{19,63,60}:sf::Color{26,45,60});
        dotMark(target,x+17,215,5,lit?green:tint);
        text(target,i==0?"A":"B",x+31,202,17,lit?green:ink,true);
        const char* status=lit?u8"已激活":u8"待激活";
        if (room.spectrum() && !lit) status=room.filter(i)==Band::Blue?u8"蓝滤片":u8"红滤片";
        text(target,status,x+66,205,14,lit?green:muted);
    }
    text(target,room.simultaneous()?u8"保持两路同时受光，直到舱门开启。":u8"接收器能储能，点亮后可移开光束。",876,251,14,muted);
    panel(target,876,284,280,1,border);
    if (open) panel(target,876,283,280*gateMotion,2,green);
    if (session.finished) {
        const bool ending=session.progress.completed()==6;
        text(target,ending?u8"全站复明":u8"光路已稳定",876,301,24,green,true);
        button(target,nextButton,ending?u8"查看终章     →":u8"下一舱     →",true);
        button(target,replayButton,u8"重玩本关");
        button(target,reviewButton,u8"观察光路");
        text(target,chapter.outcome,876,473,14,ink);
        text(target,u8"本次用时  "+clockText(session.seconds())+
             (session.assisted ? u8"    ·    辅助校准":u8"    ·    自主校准"),876,512,14,muted);
        text(target,u8"已复明  "+std::to_string(session.progress.completed())+" / 6",876,552,15,accent);
        for (int i=0;i<6;++i) panel(target,876+47.f*i,583,40,3,session.progress.best[i]?accent:border);
    } else {
        text(target,u8"光学装置",876,298,16,ink,true);
        if (room.opticCount()==2) {
            button(target,mirrorButtons[0],room.splitter()?u8"1   分束镜":u8"1   反射镜",false,selected==0);
            button(target,mirrorButtons[1],room.interlock()?u8"2   棱镜":u8"2   反射镜",false,selected==1);
        } else {
            text(target,prism?u8"三棱镜  /  P1":u8"反射镜  /  M1",876,337,16,cyan);
        }
        const auto& mirror=room.mirrors[selected];
        const bool pitch=!prism && room.scenario!=Scenario::Dawn;
        text(target,prism?u8"棱镜转角":u8"水平角",876,378,13,muted);
        text(target,angleString(prism?room.prism.roll:mirror.yaw),875,395,26,ink,true);
        if (pitch) {
            text(target,u8"俯仰角",1021,378,13,muted);
            text(target,angleString(mirror.pitch),1020,395,26,ink,true);
        }
        if (room.interlock() && selected==0) {
            text(target,u8"导轨  "+std::to_string(int(std::lround((mirror.center.x-Track::minX)*100)))+" cm",876,454,15,ink);
            button(target,slideLeft,u8"−");
            button(target,slideRight,"+");
        } else if (room.spectrum()) {
            button(target,swapButton,u8"交换 A / B 滤光片     F",false,!room.filtersSwapped);
        } else {
            text(target,room.splitter() && !selected ? u8"水平旋转会反向带动 M2。" :
                (pitch?u8"左右调水平角，上下调俯仰角。":u8"左右拖动，或用方向键微调。"),876,451,14,muted);
        }
        panel(target,876,495,280,1,border);
        if (session.hints && !open) {
            std::string hint;
            if (prism) hint=u8"参考转角  "+angleString(room.suggestedRoll());
            else {
                const auto aim=room.suggestedAim(selected);
                hint=u8"水平 "+angleString(aim.yaw);
                if (pitch) hint+=u8"   俯仰 "+angleString(aim.pitch);
                if (room.interlock()) hint+=u8"   130 cm";
            }
            text(target,hint,876,510,14,green);
            button(target,alignButton,room.spectrum() && room.filtersSwapped ? u8"校正滤片    G" : u8"对齐所选    G",true);
        } else {
            const char* tip=chapter.tip;
            if (room.scenario==Scenario::Dawn && room.progress()==1)
                tip=room.receivers[0].lit?u8"向右转镜，让光扫过 B。":u8"向左转镜，让光扫过 A。";
            if (room.scenario==Scenario::Relay && room.progress()==1)
                tip=u8"保持 M1 不动，用 M2 点亮另一座塔。";
            if (room.interlock() && selected==0) tip=u8"A / D 移镜，先把金光送过狭缝。";
            if (room.spectrum() && !room.filtersSwapped) tip=u8"转动棱镜，让红、蓝光分别对准 A、B。";
            if (room.splitter() && selected==1) tip=u8"让透过分束镜的光从 M2 反射到 B。";
            text(target,open?u8"两座接收器均已点亮。":tip,876,514,14,ink);
            text(target,open ? u8"按 R 重新校准" : u8"按 H 查看目标姿态和光路",876,552,14,muted);
        }
    }
    panel(target,24,630,1152,1,border);
    text(target,u8"左键选中并拖动    ·    方向键微调    ·    右键转视角    ·    滚轮缩放",24,646,14,muted);
    text(target,u8"C  选关      F11  全屏      Esc  主菜单",905,646,14,muted);
}
}
