#include "verify.hpp"
#include "feedback.hpp"
#include <memory>
SFML_DEFINE_DISCRETE_GPU_PREFERENCE
using namespace arc;
int main(int argc,char**argv)try{
    SetProcessDPIAware();
    if(argc==2&&std::string(argv[1])=="--verify")return arc::verify();
    using K=sf::Keyboard;using E=sf::Event;
    auto desktop=sf::VideoMode::getDesktopMode();
    unsigned fit=std::min({1440u,unsigned(desktop.width*.84f),unsigned(desktop.height*.80f*16.f/9)});
    sf::Vector2u normal{fit,fit*9/16};
    bool full=false;
    sf::RenderWindow win;
    std::unique_ptr<GPU> gpu;
    auto create=[&]{
        gpu.reset();
        auto res=full?desktop:sf::VideoMode(normal.x,normal.y);
        win.create(res,L"长夜复明    /    日蚀井",full?sf::Style::None:sf::Style::Default,sf::ContextSettings(24,0,4,3,3));
        if(!win.isOpen())throw std::runtime_error("OpenGL window creation failed");
        if(full)win.setPosition({0,0});
        win.setKeyRepeatEnabled(false);win.setFramerateLimit(60);
        win.setMouseCursorGrabbed(false);win.setMouseCursorVisible(true);
        gpu=std::make_unique<GPU>();
    };
    create();
    Play g;HUD hud;Feedback audio;
    auto cue=[&](Cue c){if(!g.mute)audio.play(c);};
    bool right=false,drag=false,active=true;sf::Vector2i prev;
    sf::Clock clock;
    float sum=0,tm=0,fps=0;
    while(win.isOpen()){
        float dt=std::clamp(clock.restart().asSeconds(),.00001f,.08f);
        fps=fps?fps*.94f+.06f/dt:1/dt;
        sf::Event e;
        while(win.pollEvent(e)){
            if(e.type==E::Closed)return 0;
            if(e.type==E::LostFocus||e.type==E::GainedFocus||e.type==E::Resized||e.type==E::MouseLeft){
                if(e.type==E::LostFocus){active=false;g.pause=true;}
                if(e.type==E::GainedFocus)active=true;
                if(e.type==E::Resized&&!full&&(e.size.width<640||e.size.height<400)&&e.size.width&&e.size.height)
                    win.setSize({std::max(640u,e.size.width),std::max(400u,e.size.height)});
                right=drag=false;
            }
            if(!active)continue;
            if(e.type==E::KeyPressed){
                auto k=e.key.code;
                if(k==K::Escape){g.pause=!g.pause;right=drag=false;continue;}
                if(k==K::F11){
                    if(!full)normal=win.getSize();full=!full;right=drag=false;
                    create();active=true;clock.restart();break;
                }
                if(k==K::R){g.reset();right=drag=false;cue(Cue::Enter);continue;}
                if(k==K::M){g.mute=!g.mute;if(g.mute)audio.stop();else cue(Cue::Light);g.say(g.mute?"音效已关":"音效已开");continue;}
                if(g.pause){if(k==K::Enter)return 0;continue;}
                if(k==K::Tab){g.swap();drag=right=false;cue(Cue::Select);}
                if(k==K::I){g.inspect();drag=right=false;}
                if(k==K::F){g.view=View{};g.view.yaw=g.w.player.x>1?180.f:0.f;g.view.pitch=0;drag=right=false;}
                if(k==K::F2)g.ui=!g.ui;
                if(k==K::F3){g.ui=true;g.debug=!g.debug;}
                if(k==K::Q){g.toggle();cue(Cue::Select);}
                if(k==K::Space){g.level();cue(Cue::Select);}
                if(k==K::E)g.interact();
                if(k==K::H){g.hints=(g.hints+1)%3;g.stamp=0;g.ui=true;}
            }
            if(g.pause)continue;
            if(e.type==E::MouseWheelScrolled&&g.view.top)
                g.view.dist=std::clamp(g.view.dist-e.mouseWheelScroll.delta,8.f,28.f);
            if(e.type==E::MouseButtonPressed){
                prev={e.mouseButton.x,e.mouseButton.y};
                if(e.mouseButton.button==sf::Mouse::Right)right=true;
                if(e.mouseButton.button==sf::Mouse::Left){
                    Ray r=g.view.camera(g.w).pointer(float(prev.x),float(prev.y),float(win.getSize().x),float(std::max(1u,win.getSize().y)));
                    Part p=g.pick(r);drag=p==Steer;
                    if(p==Filter)g.toggle();
                    if(p==Handle)g.interact();
                    if(p==Steer)g.say("左右拖动调镜    /    空格切换高度");
                    if(p!=None)cue(Cue::Select);
                }
            }
            if(e.type==E::MouseButtonReleased){
                if(e.mouseButton.button==sf::Mouse::Right)right=false;
                if(e.mouseButton.button==sf::Mouse::Left)drag=false;
            }
            if(e.type==E::MouseMoved){
                sf::Vector2i p{e.mouseMove.x,e.mouseMove.y};auto delta=p-prev;prev=p;
                if(right)g.look(float(delta.x),float(delta.y));
                else if(drag)g.turn(delta.x*(K::isKeyPressed(K::LShift)?.017f:.116f));
            }
        }
        if(!active||!win.hasFocus()||!win.getSize().x||!win.getSize().y){sf::sleep(sf::milliseconds(48));continue;}
        auto held=[](K::Key k){return K::isKeyPressed(k)?1.f:0.f;};
        int stage=g.phase();bool started=g.w.lever>0;
        sum+=dt;
        while(sum>=1.f/60){
            g.step(1.f/60,held(K::W)-held(K::S),held(K::D)-held(K::A),
                (held(K::Right)-held(K::Left))*(held(K::LShift)?3.f:23.f));
            sum-=1.f/60;
        }
        if(stage!=g.phase())cue(g.w.won?Cue::Clear:g.phase()>=2?Cue::Light:Cue::Select);
        if(!started&&g.w.lever>0)cue(Cue::Enter);
        if(!g.pause)tm+=dt;
        gpu->render(win,g.w,g.view.camera(g.w),g.view.top,tm);
        hud.paint(win,g,fps);win.display();
    }
    return 0;
}catch(const std::exception&e){MessageBoxA(nullptr,e.what(),"Eclipse Well",MB_ICONERROR|MB_OK);return 1;}
