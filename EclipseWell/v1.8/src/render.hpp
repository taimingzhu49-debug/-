#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <SFML/GpuPreference.hpp>
#include "observatory.hpp"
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
        if(w.room>1&&!top&&inspect){
            if(w.room==2){
                if(inspect==1)return {{-6.4f,3.34f,-.51f},prismOrigin,1.76f};
                if(inspect==2)return {{2.4f,2.53f,1.1f},{5.5f,2,3.09f},1.94f};
                return {{-9.33f,3.85f,-5.19f},{1.56f,2.42f,.29f},1.38f};
            }
            if(inspect<=2){V p=Network::pivot(inspect);return {p+w.net.face(inspect)*2.76f+Y*.91f-X*.41f,p,1.94f};}
            return {{-5.6f,3.71f,-4.1f},{6.84f,4.02f,0},1.50f};
        }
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
    int scene=1;
    bool dirty=true,oldTop=false;
    float last[22]{-99};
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
        if(scene!=w.room){
            scene=w.room;Mesh s;
            if(scene==4)opticBench(s);else if(!scene)wakeFloor(s);else if(scene==1)floorAndRig(s);else foundation(s,scene);upload(Floor,s);s.v.clear();
            if(scene==4)opticSky(s,false);else if(!scene)wakeShell(s,false);else if(scene==1)dome(s);else skyline(s,scene,false);upload(Dome,s);s.v.clear();
            if(scene==4)opticSky(s,true);else if(!scene)wakeShell(s,true);else if(scene==1)enclosure(s);else skyline(s,scene,true);upload(Perimeter,s);
            dirty=true;last[0]=-99;
        }
        auto& g=w.net;
        float cur[]{w.rig.slide,w.rig.lift,w.rig.yaw,w.rig.sink,w.lever,w.bridge,w.path.U,w.path.L,w.path.motor,g.prism,g.red,g.blue,g.shutter,g.door,float(g.filter),float(g.pin),w.dawn,w.lens.x,w.lens.z,w.lens.drop,float(w.lens.blue),float(w.lens.found)};
        if(std::equal(std::begin(cur),std::end(cur),last))return;
        std::copy(std::begin(cur),std::end(cur),last);
        Mesh m,p;if(scene==4)lensRig(m,p,w);else if(!scene)wakeRig(m,w);else if(scene==1){movingRig(m,p,w);bridgeDeck(m,w.bridge);}else instruments(m,p,w);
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
        // Advance a subtle tracer at constant world speed. Both children inherit
        // the distance already travelled to the splitter, not the vector index.
        float travelled[128]{};
        int index=0;
        for(auto&s:w.path.parts){
            V v=(s.b-s.a)*.5f,mid=(s.a+s.b)*.5f;
            V t=unit(cross(v,cam.eye-mid));if(len(t)<.1f)t=cam.u;
            float width=std::clamp(len(cam.eye-mid)*.014f,.082f,.32f);
            if(scene==4)width*=.62f;
            unsigned hue=s.band==1?0xff0614:s.band==2?0x008aff:scene==2?0xe4faff:0xff862c;
            sprite(mid,v,t*width,Material(hue,0,0,8,(.68f+s.energy*.58f)*s.brightness));
            sprite(mid,v,t*(width*.53f),Material(s.band==1?0xff5367:s.band==2?0x45ddff:0xffe8a5,0,0,8,1.18f*s.brightness));
            glow(s.b,.62f,.74f*s.brightness,hue);glow(s.b,.154f,1.4f*s.brightness,hue);
            if(scene>=1&&scene<=3&&index<128&&s.brightness==1.f){
                float prefix=0;
                for(int i=index-1;i>=0;i--){
                    auto& prior=w.path.parts[i];
                    if((!prior.band||prior.band==s.band)&&len(prior.b-s.a)<.001f){
                        prefix=travelled[i];break;
                    }
                }
                float span=2*len(v);
                travelled[index]=prefix+span;
                for(float d=fmodf(tm*3.65f-fmodf(prefix,5.4f)+5.4f,5.4f);d<span;d+=5.4f){
                    V front=mix(s.a,s.b,d/span);
                    float sz=std::clamp(len(front-cam.eye)*.015f,.045f,.20f);
                    V tail=mix(s.a,s.b,std::max(0.f,d-.36f)/span);
                    glow(front,sz*1.42f,.65f,hue);
                    glow(front,sz*.66f,1.34f,0xfff8e7);
                    if(d>.001f)sprite((front+tail)*.5f,(front-tail)*.5f,t*sz*.62f,Material(hue,0,0,8,.95f));
                }
            }
            ++index;
            if(s.pulse>=0){
                V front=mix(s.a,s.b,s.pulse);
                float size=std::clamp(len(front-cam.eye)*.037f,.20f,.91f);
                glow(front,size*1.66f,1.48f,hue);
                glow(front,size*.52f,2.5f,0xfff9df);
                if(s.pulse>.002f){
                    V head=mix(s.a,s.b,std::max(0.f,s.pulse-.97f/std::max(.01f,len(s.b-s.a))));
                    sprite((front+head)*.5f,(front-head)*.5f,t*width*1.72f,Material(hue,0,0,8,1.35f));
                }
            }
        }
        if(scene==1){
        glow(source,.83f,.84f);
        if(!top){
            glow(irisAt-X*.31f+Z*2.75f+Y*.15f,2.09f,(1-w.dawn)*.38f,0xff8d21);
        }
        if(!top&&w.dawn>.01f)glow(irisAt-X*.31f+Z*.44f,4.65f,w.dawn*.56f,0xffbc76);
        for(float s:{-1.f,1.f})for(int i=0;i<6;++i)
            glow({-10.15f+3.06f*i,2.45f,s*6.56f},1.26f,.51f);
        }else if(scene==2){
            glow(lamp2,.7f,.97f,0xaeeeff);
            for(int j=0;j<460;j++){
                V p{9*sinf(j*721.f)-.92f,8.f-fmodf((j*.7412f)+tm*3.1f,8.f),(j%2?1:-1)*(5.59f+1.1f*fabsf(cosf(j*37.f)))};
                sprite(p,cam.r*.008f,Y*.122f,Material(0x72dbff,0,0,7,.47f));
            }
        }else if(!scene){
            glow(wakePanel+Y*.41f,.88f,.52f,w.lever?0x4effcd:0xff9219);
            if(w.lever)glow(wakeSource,.87f,.76f);
            if(w.latched)glow(wakeGoal-X*.1f,.88f,.75f,0x4effcd);
        }else if(scene==4){
            auto& l=w.lens;
            if(l.found)glow({5.26f,l.y,-.58f},1.12f,.79f,0x35ffd4);
            if(w.won)glow({5.22f,l.y,.58f},1.33f,1.12f,0x6eeaff);
            if(w.won)for(int k=0;k<36;k++){
                V p=V{7.11f,2.1f,0}+corona(k*pi/18+tm*.17f)*(2.86f+.27f*sinf(k*5+tm*1.35f));
                glow(p,.46f,w.dawn*.77f,l.found?0x57ffcb:0xffb862);
            }
        }else if(!top)glow({7.31f,4.77f,0},.95f+4.93f*w.dawn,.21f+w.dawn*.83f,0xffb848);
        for(int i=0;i<280;i++){
            float t=tm*.09f+i;
            V p{8.57f*sinf(i*112.61f)+.17f*sinf(t),.42f+7.4f*fabsf(sinf(i*44.31f))+.25f*sinf(1.7f*t),6.51f*cosf(i*36.55f)+.17f*cosf(t)};
            glow(p,.023f+.012f*w.dawn,.26f+w.dawn*.47f,0xffe1a4);
        }
        // A powered lane is marked only while the player still has to walk it.
        bool bridgeLane=scene==1&&!w.latched&&w.bridge>=1;
        bool gateLane=scene==2&&!w.net.pin&&w.net.door>=1;
        if((bridgeLane||gateLane)&&!w.won){
            const float laneZ=bridgeLane?lane:-4.45f;
            for(int k=0;k<13;k++){
                float x=-8.8f+k*.91f;
                float ripple=sat(1.f-std::abs(std::remainder(x-3.1f*tm,4.55f))*.96f);
                V tip{x,.048f,laneZ};
                for(float side:{-1.f,1.f}){
                    V arm=V{-.108f,0,.135f*side};
                    V edge=unit(cross(arm,Y));
                    sprite(tip+arm,arm,edge*.063f,Material(0x4af8eb,0,0,8,.95f+2.2f*ripple));
                    sprite(tip+arm,arm,edge*.135f,Material(0x148bdb,0,0,8,.28f+.54f*ripple));
                }
            }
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
        if(cam.eye.y>5.7f)top=true; // Remove overhead beams when entering calibration view.
        target.setActive(true);
        machinery(w);
        sf::Glsl::Vec4 red(0,0,0,0),blue(0,0,0,0);
        if(scene==2||scene==3){
            for(const auto& seg:w.path.parts){
                if(seg.band==1||seg.band==2)
                    (seg.band==1?red:blue)={seg.b.x,seg.b.y,seg.b.z,seg.energy*seg.brightness};
            }
        }
        for(auto* prog:{&sh,&reflected}){
            prog->setUniform("zone",float(scene));
            prog->setUniform("redHit",red);prog->setUniform("blueHit",blue);
        }
        particles(w,cam,tm,top);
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
        V mp=w.rig.mirror(),mn=w.rig.mirrorN();
        int select=cam.eye.z>0?2:1;
        if(!scene){mp=wakePivot;mn=w.wakeNormal();}
        if(scene==3){mp=Network::pivot(select);mn=w.net.face(select);}
        bool mirrorView=detailed&&scene!=4&&scene!=2&&dot(cam.f,mp-cam.eye)>-.9f&&dot(cam.eye-mp,mn)>0;
        sh.setUniform("reflectAt",sf::Glsl::Vec3(mp.x,mp.y,mp.z));
        if(deckView)bounce(polish,cam,{},Y,fx,w,false);
        if(mirrorView)bounce(reflection,cam,mp,mn,fx,w,top);
        target.setActive(true);
        glViewport(0,0,sz.x,sz.y);
        bindArrays();glEnable(0x809D);
        glClearColor(.013f,.024f,.048f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        uniformCamera(sh,cam.eye,cam.f,cam.r,cam.u,fx,cam.focal);
        V end=w.path.parts.empty()?V{0,-99,0}:w.path.parts.back().b;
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
