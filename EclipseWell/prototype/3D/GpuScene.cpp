#include "GpuScene.h"
#include <SFML/OpenGL.hpp>
#include <algorithm>
#include <cmath>

namespace room3d {
namespace {
// Screen-space triangles interpolate (s/z, t/z, 1/z). Divide at the pixel
// to keep the deck texture anchored to the floor as the camera turns.
constexpr char floorFragment[] = R"GLSL(
#version 120
uniform sampler2D deck;
void main() {
    vec2 uv = gl_TexCoord[0].xy / gl_TexCoord[0].z;
    vec3 texel = texture2D(deck, uv).rgb;
    float falloff = 1.0 / (1.0 + dot(uv*uv,vec2(.78,.54)));
    float rim = max(0.0,-uv.y-.28);
    vec3 light = vec3(1,5,11)+falloff*vec3(9,21,31)+rim*vec3(3,19,29);
    gl_FragColor = vec4(texel*vec3(.18,.32,.48)+light/255.0,1.0);
}
)GLSL";
}

bool GpuScene::resize(unsigned w, unsigned h) {
    if (!sf::Shader::isAvailable()) return false;
    if (!compiled) {
        if (!floorShader.loadFromMemory(floorFragment,sf::Shader::Fragment)) return false;
        floorShader.setUniform("deck",sf::Shader::CurrentTexture);
        compiled=true;
    }
    antialiasing=std::min(4u,sf::RenderTexture::getMaximumAntialiasingLevel());
    sf::ContextSettings settings(24,0,antialiasing);
    if (!frame.create(w,h,settings)) {
        antialiasing=0;
        if (!frame.create(w,h,sf::ContextSettings(24))) return false;
    }
    if (!frame.setActive()) return false;
    if (antialiasing) {
        GLint count=0;
        glGetIntegerv(0x80A9,&count); // GL_SAMPLES
        antialiasing=unsigned(std::max(0,count));
    }
    frame.setSmooth(false);
    return background.create(w,h);
}

void GpuScene::setDeck(const sf::Image& image) {
    hasDeck=image.getSize().x && deck.loadFromImage(image);
    if (hasDeck) {
        deck.setSmooth(true);
        deck.setRepeated(true);
        deck.generateMipmap();
    }
}

void GpuScene::begin(const sf::Uint8* sky, bool changed) {
    if (changed) background.update(sky);
    solid.clear();
    tiles.clear();
    overlay.clear();
    light.clear();
}

void GpuScene::face(ScreenPoint a, ScreenPoint b, ScreenPoint c, sf::Color color,
                    const sf::Color* corners, bool writeDepth, bool textured, Vec3 p, Vec3 q, Vec3 r) {
    if (textured && hasDeck) {
        const auto map=[color](ScreenPoint v, Vec3 world) {
            return Vertex{v,color,.24f*world.x*v.inverseDepth,.24f*world.z*v.inverseDepth,v.inverseDepth};
        };
        tiles.push_back(map(a,p));
        tiles.push_back(map(b,q));
        tiles.push_back(map(c,r));
        return;
    }
    auto& batch=writeDepth ? solid : overlay;
    batch.push_back({a,color});
    batch.push_back({b,corners?corners[0]:color});
    batch.push_back({c,corners?corners[1]:color});
}

void GpuScene::quad(Batch& batch, Vertex a, Vertex b, Vertex c, Vertex d) {
    batch.push_back(a); batch.push_back(b); batch.push_back(c);
    batch.push_back(a); batch.push_back(c); batch.push_back(d);
}

void GpuScene::stroke(ScreenPoint a, ScreenPoint b, float width, sf::Color color) {
    const float dx=b.x-a.x,dy=b.y-a.y;
    const float length=std::sqrt(dx*dx+dy*dy);
    if (length<.001f) return;
    const float x=-dy*.5f*width/length, y=dx*.5f*width/length;
    const auto edge=[=](ScreenPoint p,float sign) {
        return Vertex{{p.x+sign*x,p.y+sign*y,p.inverseDepth+.0001f},color};
    };
    quad(overlay,edge(a,-1),edge(b,-1),edge(b,1),edge(a,1));
}

void GpuScene::beam(ScreenPoint a, ScreenPoint b, float scale, sf::Color tint, bool spectral) {
    const float dx=b.x-a.x,dy=b.y-a.y;
    const float length=std::sqrt(dx*dx+dy*dy);
    if (length<.001f) return;
    const float x=-dy*scale/length, y=dx*scale/length;
    const auto edge=[=](ScreenPoint p,float d) {
        const float glow=std::max(0.f,1.f-.12f*std::abs(d));
        const float core=std::clamp(1.7f-std::abs(d),0.f,1.f);
        const auto mix=[=](int c) {return sf::Uint8(c+(255-c)*core*(spectral?.28f:.86f));};
        const auto alpha=sf::Uint8(255.f*std::max(core,glow*glow*glow*glow*.92f));
        return Vertex{{p.x+x*d,p.y+y*d,p.inverseDepth+.00009f},
                      {mix(tint.r),mix(tint.g),mix(tint.b),alpha}};
    };
    float prev=-8.4f;
    for(float d:{-6.f,-4.f,-2.6f,-1.7f,-1.45f,-.7f,.7f,1.45f,1.7f,2.6f,4.f,6.f,8.4f}) {
        quad(overlay,edge(a,prev),edge(b,prev),edge(b,d),edge(a,d));
        prev=d;
    }
}

// Only labels and moving pulses need a CPU visibility query. Testing their
// point against projected opaque faces avoids synchronous GPU depth readback.
bool GpuScene::occluded(ScreenPoint p, float bias) const {
    const auto covered=[&](const Batch& batch) {
        for(size_t i=0;i<batch.size();i+=3) {
            const auto a=batch[i].p, b=batch[i+1].p, c=batch[i+2].p;
            if ((a.x<p.x && b.x<p.x && c.x<p.x) || (a.x>p.x && b.x>p.x && c.x>p.x) ||
                (a.y<p.y && b.y<p.y && c.y<p.y) || (a.y>p.y && b.y>p.y && c.y>p.y)) continue;
            const float area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
            if(std::abs(area)<1.e-6f) continue;
            const float u=((p.x-a.x)*(c.y-a.y)-(p.y-a.y)*(c.x-a.x))/area;
            const float v=((p.y-a.y)*(b.x-a.x)-(p.x-a.x)*(b.y-a.y))/area;
            if (u>=0 && v>=0 && u+v<=1 &&
                a.inverseDepth*(1-u-v)+u*b.inverseDepth+v*c.inverseDepth>p.inverseDepth+bias) return true;
        }
        return false;
    };
    return covered(solid) || covered(tiles);
}

void GpuScene::glow(ScreenPoint p, float radius, sf::Color color) {
    const auto at=[=](float r,float a) {
        const float f=.88f*(1-r*r)/(1+18*r*r);
        return Vertex{{p.x+std::cos(a)*r*radius,p.y+std::sin(a)*r*radius,p.inverseDepth},
                      {color.r,color.g,color.b,sf::Uint8(255*f)}};
    };
    for(int i=0;i<24;++i) {
        const float a=i*pi/12,b=(i+1)*pi/12;
        float prev=0;
        for(float r:{.07f,.15f,.25f,.4f,.6f,.8f,1.f}) {
            quad(light,at(prev,a),at(r,a),at(r,b),at(prev,b));
            prev=r;
        }
    }
}

void GpuScene::submit(const Batch& batch) {
    if (batch.empty()) return;
    const auto* base=batch.data();
    glVertexPointer(3,GL_FLOAT,sizeof(Vertex),&base->p.x);
    glColorPointer(4,GL_UNSIGNED_BYTE,sizeof(Vertex),&base->color.r);
    glTexCoordPointer(3,GL_FLOAT,sizeof(Vertex),&base->s);
    glDrawArrays(GL_TRIANGLES,0,GLsizei(batch.size()));
}

void GpuScene::finish() {
    frame.clear(sf::Color::Black);
    frame.draw(sf::Sprite(background));
    frame.pushGLStates();
    const auto size=frame.getSize();
    glViewport(0,0,size.x,size.y);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // z stores reciprocal distance, so nearer points have greater z.
    glOrtho(0,size.x,size.y,0,-5.1,0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    // The parent window itself may have no MSAA. Explicitly enable it on
    // this offscreen framebuffer even if the window disabled it.
    if (antialiasing) glEnable(0x809D); // GL_MULTISAMPLE, absent from Windows GL 1.1 headers
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glClearDepth(1);
    glClear(GL_DEPTH_BUFFER_BIT);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
    glDisable(GL_BLEND);
    if (!tiles.empty()) {
        sf::Texture::bind(&deck);
        sf::Shader::bind(&floorShader);
        submit(tiles);
        sf::Shader::bind(nullptr);
        sf::Texture::bind(nullptr);
    }
    glDisable(GL_TEXTURE_2D);
    submit(solid);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    submit(overlay);
    glDisable(GL_DEPTH_TEST);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    submit(light);
    frame.popGLStates();
    frame.display();
}
}
