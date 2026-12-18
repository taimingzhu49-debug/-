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
    Checkpoint save;g.title=true;g.saved=save.read();g.ready=g.saved.stage!=0;
    auto enter=[&](bool resume){
        g.start(resume);if(g.ready&&!resume&&!g.demo){g.saved={};if(!save.write({}))g.say("未能清除旧检查点");g.ready=false;}
        if(g.demo)g.say("演示模式    /    不写入个人存档");
        if(!audio.h)g.say("音频设备不可用，已静音运行");
    };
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
                if(e.type==E::LostFocus){active=false;g.pause=!g.title;}
                if(e.type==E::GainedFocus)active=true;
                if(e.type==E::Resized&&!full&&(e.size.width<640||e.size.height<400)&&e.size.width&&e.size.height)
                    win.setSize({std::max(640u,e.size.width),std::max(400u,e.size.height)});
                right=drag=false;
            }
            if(!active)continue;
            if(e.type==E::KeyPressed){
                auto k=e.key.code;
                if(k==K::Escape){if(g.title)return 0;g.pause=!g.pause;right=drag=false;continue;}
                if(k==K::F11){
                    if(!full)normal=win.getSize();full=!full;right=drag=false;
                    create();active=true;clock.restart();break;
                }
                if(k==K::M){g.mute=!g.mute;g.say(g.mute?"声音已关":"声音已开");continue;}
                if(k==K::F4){g.rich=!g.rich;g.say(g.rich?"精细反射":"流畅模式    /    关闭二次绘制");continue;}
                if(k==K::C){g.cinema=!g.cinema;g.say(g.cinema?"通关时切至观测窗":"通关时保留当前视角");continue;}
                if(g.title){if(k==K::D){g.demo=true;enter(false);}else if(k==K::Enter||k==K::N)enter(k==K::Enter&&g.ready);continue;}
                if(k==K::R){
                    if(g.resetAsk>0){g.reset();if(!g.demo&&!save.write({}))g.say("未能清除旧检查点");right=drag=false;}
                    else{g.resetAsk=2.5f;g.ui=true;g.pause=false;g.say(g.demo?"再次按 R 从头演示":"再次按 R 从头开始，清除本关检查点");}
                    continue;
                }
                if(g.pause){if(k==K::Enter)return 0;continue;}
                if(k==K::Z)g.revert();
                if(k==K::Left||k==K::Right)g.remember();
                if(k==K::Tab){g.swap();drag=right=false;}
                if(k==K::I){g.inspect();drag=right=false;}
                if(k==K::F){g.view=View{};g.view.yaw=g.w.player.x>1?180.f:0.f;g.view.pitch=0;drag=right=false;}
                if(k==K::F2)g.ui=!g.ui;
                if(k==K::F3){g.ui=true;g.debug=!g.debug;}
                if(k==K::Q){g.toggle();}
                if(k==K::Space){g.level();}
                if(k==K::E)g.interact();
                if(k==K::H){g.hints=(g.hints+1)%4;g.stamp=0;g.ui=true;}
            }
            if(g.title){
                if(e.type==E::MouseButtonPressed&&e.mouseButton.button==sf::Mouse::Left){
                    auto size=win.getSize();float s=std::min(size.x/1280.f,size.y/720.f);
                    float x=e.mouseButton.x-size.x*.079f,y=e.mouseButton.y-size.y*.30f;
                    if(x>=0&&x<244*s&&y>=242*s&&y<=295*s)enter(g.ready);
                }
                continue;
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
                    if(drag)g.remember();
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
        int checkpointBefore=g.saved.stage;
        sum+=dt;
        while(sum>=1.f/60){
            g.step(1.f/60,held(K::W)-held(K::S),held(K::D)-held(K::A),
                (held(K::Right)-held(K::Left))*(held(K::LShift)?3.f:23.f));
            sum-=1.f/60;
        }
        auto progress=Memory::take(g.w);
        if(!g.demo&&!g.title&&progress.stage!=checkpointBefore&&(progress.stage||g.w.player.x< -1.85f)){
            g.saved=progress;
            if(save.write(progress)){g.ready=progress.stage>0;
                if(progress.stage==2)g.say("桥锁已扣合    /    检查点已保存");
            }else g.say("不能写入检查点");
        }
        if(!g.pause)tm+=dt;
        auto c=g.camera();
        auto xy=sf::Mouse::getPosition(win);auto sz=win.getSize();
        g.hovering=(!g.title&&!g.view.inspect&&xy.x>=0&&xy.y>=0&&unsigned(xy.x)<sz.x&&unsigned(xy.y)<sz.y)?
            g.pick(c.pointer(float(xy.x),float(xy.y),float(sz.x),float(sz.y))):None;
        audio.pump(g);gpu->detailed=g.rich;
        gpu->render(win,g.w,c,g.view.top,tm);
        hud.paint(win,g,fps);win.display();
    }
    return 0;
}catch(const std::exception&e){MessageBoxA(nullptr,e.what(),"Eclipse Well",MB_ICONERROR|MB_OK);return 1;}
