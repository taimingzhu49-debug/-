#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <SFML/GpuPreference.hpp>
#include "hall.hpp"
#include "shaders.hpp"
#include <stdexcept>
#include <string>
#include <iostream>
namespace arc{
struct Camera{
    V eye,f,r,u;
    float focal;
    Camera(V e,V target,float fy):eye(e),f(unit(target-e)),r(unit(cross(f,Y))),u(cross(r,f)),focal(fy){}
    V project(V p,float width,float height)const{
        V q=p-eye;float z=dot(q,f),s=focal*.5f*height/std::max(z,.001f);
        return {width*.5f+s*dot(q,r),height*.5f-s*dot(q,u),z};
    }
    Ray pointer(float x,float y,float width,float height)const{
        return {eye,unit(f+r*((2*x-width)/(height*focal))+u*((height-2*y)/(height*focal)))};
    }
};
struct View{
    bool top=false;
    static Camera opening(float now){
        float t=sinf(now*.135f);
        return {{-6.36f+.32f*t,2.17f+.082f*t,-4.52f},{-1.84f,2.66f,-4.27f+.24f*t},1.68f};
    }
    int inspect=0;
    float yaw=18,pitch=5,orbit=63,tilt=55,dist=19.55f;
    Camera camera(const World&w)const{
        if(inspect==1)return {{-6.65f,1.96f,-1.47f},{-8.35f,1.27f,0},1.85f};
        if(inspect==2)return {{-2.77f,w.rig.mirror().y-.89f,-1.26f},w.rig.mirror(),1.86f};
        if(inspect==3)return {{-8.96f,2.26f,-3.34f},{2.98f,3.35f,-1.15f},1.61f};
        if(!top)return {w.player,w.player+heading(yaw)*cosf(rad(pitch))+Y*sinf(rad(pitch)),1.51f};
        V p{-.93f,1.12f,0};
        return {p-heading(orbit)*(dist*cosf(rad(tilt)))+Y*(dist*sinf(rad(tilt))),p,1.69f};
    }
};
struct GPU{
    using Gen=void(APIENTRY*)(GLsizei,GLuint*);
    using Bind=void(APIENTRY*)(GLenum,GLuint);
    using Del=void(APIENTRY*)(GLsizei,const GLuint*);
    using Data=void(APIENTRY*)(GLenum,std::ptrdiff_t,const void*,GLenum);
    Gen gen=(Gen)sf::Context::getFunction("glGenBuffers");
    Bind bind=(Bind)sf::Context::getFunction("glBindBuffer");
    Del del=(Del)sf::Context::getFunction("glDeleteBuffers");
    Data data=(Data)sf::Context::getFunction("glBufferData");
    static constexpr unsigned buffer=0x8892;
    enum ID{Floor,Dome,Perimeter,Machine,Pane,Sky,Flares,Count};
    GLuint id[Count]{};int size[Count]{};
    sf::Shader sh,depth;
    sf::RenderTexture shadow,polish,reflection;
    bool detailed=true;
    sf::Shader reflected;
    void uniformCamera(sf::Shader& s,V pos,V f,V r,V up,float fx,float fy){
        auto v3=[](V v){return sf::Glsl::Vec3(v.x,v.y,v.z);};
        s.setUniform("eye",v3(pos));s.setUniform("forwardV",v3(f));s.setUniform("rightV",v3(r));s.setUniform("upV",v3(up));
        s.setUniform("lens",sf::Glsl::Vec2(fx,fy));s.setUniform("shadowPass",false);
    }
    bool dirty=true,oldTop=false;
    float last[7]{-99};
    GPU(){
        if(!gen||!bind||!del||!data||!sf::Shader::isAvailable())throw std::runtime_error("OpenGL shader support is unavailable.");
        if(!sh.loadFromMemory(vertex,fragment)||!depth.loadFromMemory(vertex,depthShader))
            throw std::runtime_error("Cannot build GLSL programs.");
        if(!shadow.create(1792,1792,sf::ContextSettings(24)))throw std::runtime_error("Cannot create shadow map.");
        sh.setUniform("shadowTex",shadow.getTexture());
        if(!reflected.loadFromMemory(vertex,fragment))throw std::runtime_error("Reflection program failed.");
        if(!polish.create(768,432,sf::ContextSettings(24))||!reflection.create(1344,756,sf::ContextSettings(24)))
            throw std::runtime_error("Cannot allocate reflection surfaces.");
        reflected.setUniform("shadowTex",shadow.getTexture());
        polish.setSmooth(true);reflection.setSmooth(true);
        sh.setUniform("deckMap",polish.getTexture());sh.setUniform("mirrorMap",reflection.getTexture());
        gen(Count,id);
        Mesh m;floorAndRig(m);upload(Floor,m);m.v.clear();
        dome(m);upload(Dome,m);m.v.clear();
        enclosure(m);upload(Perimeter,m);m.v.clear();
        m.box({0,0,0},{78,78,78},space);upload(Sky,m);
    }
    ~GPU(){if(del)del(Count,id);}
    void upload(ID i,const Mesh&m){
        bind(buffer,id[i]);size[i]=int(m.v.size());
        data(buffer,m.v.size()*sizeof(Vertex),m.v.data(),i==Flares?0x88e0:0x88e4);
        bind(buffer,0);
    }
    void draw(ID i){
        if(!size[i])return;
        bind(buffer,id[i]);
        glVertexPointer(3,GL_FLOAT,sizeof(Vertex),(void*)offsetof(Vertex,p));
        glNormalPointer(GL_FLOAT,sizeof(Vertex),(void*)offsetof(Vertex,n));
        glColorPointer(4,GL_FLOAT,sizeof(Vertex),(void*)offsetof(Vertex,col));
        glTexCoordPointer(3,GL_FLOAT,sizeof(Vertex),(void*)offsetof(Vertex,rough));
        glDrawArrays(GL_TRIANGLES,0,size[i]);
    }
    void bindArrays(){
        glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);
        glDepthFunc(GL_LEQUAL);glDisable(GL_SCISSOR_TEST);glDisable(GL_ALPHA_TEST);
    }
    void finish(){
        bind(buffer,0);sf::Shader::bind(nullptr);glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_VERTEX_ARRAY);glDisableClientState(GL_COLOR_ARRAY);glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        glDepthMask(GL_TRUE);glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);
    }
    void machinery(const World&w){
        float cur[]{w.rig.slide,w.rig.lift,w.rig.yaw,w.rig.sink,w.lever,w.bridge,w.path.U};
        if(std::equal(std::begin(cur),std::end(cur),last))return;
        std::copy(std::begin(cur),std::end(cur),last);
        Mesh m,p;movingRig(m,p,w);bridgeDeck(m,w.bridge);
        upload(Machine,m);upload(Pane,p);dirty=true;
    }
    void particles(const World&w,const Camera&cam,float tm,bool top){
        Mesh m;
        auto sprite=[&](V p,V a,V b,Material mat){
            auto add=[&](float x,float y){m.pt(p+a*x+b*y,{x,y,0},mat);};
            add(-1,-1);add(1,-1);add(1,1);add(-1,-1);add(1,1);add(-1,1);
        };
        auto glow=[&](V p,float rad,float power,unsigned col=0xffa039){
            sprite(p+unit(cam.eye-p)*.052f,cam.r*rad,cam.u*rad,Material(col,0,0,7,power));
        };
        for(auto&s:w.path.parts){
            V v=(s.b-s.a)*.5f,mid=(s.a+s.b)*.5f;
            V t=unit(cross(v,cam.eye-mid));if(len(t)<.1f)t=cam.u;
            float width=std::clamp(len(cam.eye-mid)*.014f,.082f,.32f);
            sprite(mid,v,t*width,Material(0xff862c,0,0,8,.68f+s.energy*.58f));
            sprite(mid,v,t*(width*.53f),Material(0xffe8a5,0,0,8,1.18f));
            glow(s.b,.62f,.74f);glow(s.b,.154f,1.4f);
        }
        glow(source,.83f,.84f);
        if(!top){
            glow(irisAt-X*.31f+Z*2.75f+Y*.15f,2.09f,(1-w.dawn)*.38f,0xff8d21);
        }
        if(!top&&w.dawn>.01f)glow(irisAt-X*.31f+Z*.44f,4.65f,w.dawn*.56f,0xffbc76);
        for(float s:{-1.f,1.f})for(int i=0;i<6;++i)
            glow({-10.15f+3.06f*i,2.45f,s*6.56f},1.26f,.51f);
        for(int i=0;i<280;i++){
            float t=tm*.09f+i;
            V p{8.57f*sinf(i*112.61f)+.17f*sinf(t),.42f+7.4f*fabsf(sinf(i*44.31f))+.25f*sinf(1.7f*t),6.51f*cosf(i*36.55f)+.17f*cosf(t)};
            glow(p,.023f+.012f*w.dawn,.26f+w.dawn*.47f,0xffe1a4);
        }
        upload(Flares,m);
    }
    // 镜面关于平面 p,n 对称，虚拟相机的三根轴也一起反射。主视口和反射纹理用同一组归一化坐标。
    void bounce(sf::RenderTexture& rt,const Camera& c,V p,V n,float fx,const World&w,bool top){
        if(dot(c.eye-p,n)<0)n=-n;
        rt.setActive(true);bindArrays();
        auto sz=rt.getSize();glViewport(0,0,sz.x,sz.y);
        glClearColor(.014f,.024f,.055f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        uniformCamera(reflected,p+reflect(c.eye-p,n),reflect(c.f,n),reflect(c.r,n),reflect(c.u,n),fx,c.focal);
        reflected.setUniform("section",sf::Glsl::Vec4(n.x,n.y,n.z,-dot(n,p)));
        reflected.setUniform("pass",1);reflected.setUniform("dawn",w.dawn);
        reflected.setUniform("impact",sf::Glsl::Vec3(-80,-80,-80));
        sf::Shader::bind(&reflected);draw(Machine);draw(top?Perimeter:Dome);draw(Floor);draw(Sky);
        finish();rt.display();
    }
    void render(sf::RenderTarget& target,const World&w,const Camera&cam,bool top,float tm){
        target.setActive(true);
        machinery(w);particles(w,cam,tm,top);
        if(dirty||top!=oldTop){
            shadow.setActive(true);bindArrays();glViewport(0,0,1792,1792);
            glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            depth.setUniform("shadowPass",true);
            sf::Shader::bind(&depth);draw(Floor);draw(Machine);finish();shadow.display();
            target.setActive(true);dirty=false;oldTop=top;
        }
        auto sz=target.getSize();
        float fx=cam.focal*sz.y/sz.x;
        bool deckView=detailed&&!top;
        bool mirrorView=detailed && dot(cam.f,w.rig.mirror()-cam.eye)>-.9f && dot(cam.eye-w.rig.mirror(),w.rig.mirrorN())>0;
        if(deckView)bounce(polish,cam,{},Y,fx,w,false);
        if(mirrorView)bounce(reflection,cam,w.rig.mirror(),w.rig.mirrorN(),fx,w,top);
        target.setActive(true);
        glViewport(0,0,sz.x,sz.y);
        bindArrays();glEnable(0x809D);
        glClearColor(.013f,.024f,.048f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        uniformCamera(sh,cam.eye,cam.f,cam.r,cam.u,fx,cam.focal);
        V end=w.path.parts.back().b;
        sh.setUniform("impact",sf::Glsl::Vec3(end.x,end.y,end.z));
        sh.setUniform("pass",0);sh.setUniform("frame",sf::Glsl::Vec2(float(sz.x),float(sz.y)));
        sh.setUniform("dawn",w.dawn);
        sh.setUniform("mirrored",mirrorView);sh.setUniform("polished",deckView);
        sh.setUniform("aerial",top);
        sf::Shader::bind(&sh);
        draw(Floor);draw(Machine);draw(top?Perimeter:Dome);draw(Sky);
        glEnable(GL_BLEND);glDepthMask(GL_FALSE);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);draw(Pane);
        glBlendFunc(GL_ONE,GL_ONE);draw(Flares);finish();
        target.resetGLStates();
    }
};
}
