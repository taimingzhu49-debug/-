#pragma once
#include "play.hpp"
#include <fstream>
// 无窗口测试：从实际发布程序加载同一套源码、着色器、字体和运行库。
namespace arc{
inline int verify(){
    std::ofstream out("verification.txt");
    try{
        sf::RenderTexture target;
        if(!target.create(1920,1080,sf::ContextSettings(24,0,4)))return 11;
        target.setActive(true);
        out<<glGetString(GL_RENDERER)<<" | "<<glGetString(GL_VERSION)<<std::endl;
        int samples=0;glGetIntegerv(0x80a9,&samples);
        out<<"1920 x 1080   MSAA samples "<<samples<<std::endl;
        GPU gpu;HUD hud;Play g;
        auto draw=[&](float tm){
            gpu.render(target,g.w,g.view.camera(g.w),g.view.top,tm);
            hud.paint(target,g);target.display();
            if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL error");
        };
        auto shot=[&](std::string name){
            draw(0);
            auto img=target.getTexture().copyToImage();
            if(!img.saveToFile(name+".png"))throw std::runtime_error("Cannot save frame");
            out<<name<<"  motor "<<g.w.path.motor<<" low "<<g.w.path.L<<" high "<<g.w.path.U<<std::endl;
        };
        bool ok=true;
        auto check=[&](bool pass,const char* txt){out<<(pass?"OK  ":"FAIL  ")<<txt<<std::endl;ok=ok&&pass;};
        auto wait=[&](int n,float walk=0,float angle=0){for(int i=0;i<n;++i)g.step(1.f/60,walk,0,angle);};
        shot("start-HD");
        auto pick=[&](V pos){
            auto cam=g.view.camera(g.w);V p=cam.project(pos,1920,1080);
            return g.pick(cam.pointer(p.x,p.y,1920,1080));
        };
        check(pick(g.w.rig.plate())==Filter&&pick(g.w.rig.mirror())==Steer,"camera picking");
        g.swap();g.toggle();wait(190);
        check(g.w.bridge==1&&g.w.path.L==0,"crossing extended");
        shot("bridge-HD");g.swap();g.view.yaw=0;g.view.pitch=0;
        wait(197,1);g.interact();wait(100);
        check(g.w.latched&&g.w.path.L==1,"on-foot latch unlocks direct beam");
        g.toggle();g.swap();g.level();wait(100);
        check(g.w.path.U==0&&!g.w.won,"unmodified aim misses upper sensor");
        wait(64,0,23.f);wait(15);g.debug=true;shot("path-HD");
        check(g.w.path.U>.47f&&g.w.path.L==.5f&&!g.w.won,"both rings active, charging");
        g.debug=false;wait(285);
        check(g.w.won&&g.w.dawn==1,"dawn after sustained power");
        g.swap();wait(197,-1);g.view=View{};shot("finish-HD");
        g.inspect();draw(2);g.inspect();draw(2);g.inspect();shot("observatory-HD");g.inspect();
        check(g.w.won&&g.view.inspect==0,"inspection camera round trip");
        g.reset();check(g.w.bridge==0&&!g.w.won&&!g.view.top,"reset");
        std::vector<float> dt;
        for(int i=0;i<75;i++){
            sf::Clock clock;
            g.look(1.2f,0);wait(1);draw(i*.016f);glFinish();
            if(i>=15)dt.push_back(clock.getElapsedTime().asSeconds()*1000.f);
        }
        std::sort(dt.begin(),dt.end());
        out<<"60 rotating offscreen frames, milliseconds. median "<<dt[30]<<" p95 "<<dt[56]<<" max "<<dt.back()<<std::endl;
        for(auto s:{sf::Vector2u{960,540},sf::Vector2u{1280,800},sf::Vector2u{2560,1440},sf::Vector2u{3840,2160}}){
            if(!target.create(s.x,s.y,sf::ContextSettings(24)))throw std::runtime_error("resize");
            g.swap();draw(2);
            out<<s.x<<" x "<<s.y<<" "; check(target.getSize()==s,"resize and swap camera");
        }
        return ok?0:12;
    }catch(std::exception&e){out<<e.what()<<std::endl;return 10;}
}
}
