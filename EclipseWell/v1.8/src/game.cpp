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
        win.create(res,L"长夜复明    /    引光  1.8",full?sf::Style::None:sf::Style::Default,sf::ContextSettings(24,0,4,3,3));
        if(!win.isOpen())throw std::runtime_error("OpenGL window creation failed");
        if(full)win.setPosition({0,0});
        win.setKeyRepeatEnabled(false);win.setFramerateLimit(60);
        win.setMouseCursorGrabbed(false);win.setMouseCursorVisible(true);
        gpu=std::make_unique<GPU>();
    };
    create();
    Play g;HUD hud;Feedback audio;
    Checkpoint save;
    bool bookOK=true,spin=false;
    bool right=false,drag=false,tracking=false,active=true;sf::Vector2i prev;
    auto title=[&]{
        int unlock=g.unlocked;
        g=Play{};g.title=true;save.options(g,false);g.saved=save.read();
        bookOK=save.loadBook(g.book);g.saveError=!bookOK;
        if(bookOK&&g.saved.stage==3&&!g.book.has(g.saved.room-1)){
            Play restored;restored.saved=g.saved;restored.ready=true;restored.start(true);
            if(restored.w.won)g.book.take(restored.w,false);
        }
        g.ready=g.saved.stage>0;g.unlocked=std::max(unlock,g.saved.unlocked);g.row=g.ready?0:1;
        right=drag=false;
    };
    title();
    auto persist=[&]{
        if(g.title||g.review||!g.w.room)return;
        if(g.w.room==4||(!g.demo&&g.w.won)){
            g.recordState();
            g.saveError=!bookOK||!save.storeBook(g.book);
        }
        if(g.demo||g.w.room==4)return;
        auto m=Memory::take(g.w);m.unlocked=g.unlocked;
        
        g.saved=m;
        if(!save.write(m))g.say("无法写入检查点。请检查本地目录权限。");
    };
    auto begin=[&](int id,bool demo,bool resume){
        g.demo=demo;
        if(id==4)g.resumeBonus();else if(resume)g.start(true);else g.chapter(id);
        g.menu=0;right=drag=false;g.resetAsk=0;g.ready=false;
        if(id==4)return;
        if(demo)g.say("独立演示    /    不覆盖个人存档");
        else if(!resume)persist();
    };
    auto menu=[&](int change){
        int i=g.row;
        if(!g.menu){
            if(i==0&&g.ready)begin(1,false,true);
            if(i==1){if(g.ready&&g.resetAsk<=0){g.resetAsk=3;return true;}begin(0,false,false);}
            if(i==2||i==3){g.menu=i-1;g.row=0;}
            if(i==4){g.menu=3;g.row=0;}
            if(i==5)return false;
        }else if((g.menu==1||g.menu==3)&&i<3){
            if(i<g.unlocked||g.menu==3)begin(i+1,true,false);
        }else if(g.menu==2&&i<7){
            if(i==0){g.volume=std::clamp(g.volume+change,0,10);g.mute=false;}
            if(i>=1&&i<=3){int& bus=i==1?g.music:i==2?g.stepsLevel:g.effects;bus=std::clamp(bus+change,0,10);g.mute=false;}
            if(i>=1&&i<=3)audio.score.preview(i);
            if(i==4)g.sensitivity=std::clamp(g.sensitivity+change,1,10);
            if(i==5)g.rich=!g.rich;
            if(i==6)g.cinema=!g.cinema;
            save.options(g,true);
        }else {g.row=g.menu+1;g.menu=0;}
        return true;
    };
    // focus and drag are always local to the visible window.

    sf::Clock clock;
    float sum=0,tm=0,fps=0;
    while(win.isOpen()){
        float dt=std::clamp(clock.restart().asSeconds(),.00001f,.08f);
        if(g.title){g.resetAsk-=dt;if(g.menu||g.row!=1)g.resetAsk=0;}
        fps=fps?fps*.94f+.06f/dt:1/dt;
        sf::Event e;
        while(win.pollEvent(e)){
            if(e.type==E::Closed){persist();return 0;}
            if(e.type==E::LostFocus||e.type==E::GainedFocus||e.type==E::Resized||e.type==E::MouseLeft){
                if(e.type==E::LostFocus){active=false;g.pause=!g.title;}
                if(e.type==E::GainedFocus)active=true;
                if(e.type==E::Resized&&!full&&(e.size.width<640||e.size.height<400)&&e.size.width&&e.size.height)
                    win.setSize({std::max(640u,e.size.width),std::max(400u,e.size.height)});
                right=drag=false;
            }
            if(!g.chart||e.type==E::MouseButtonReleased||e.type==E::LostFocus||e.type==E::MouseLeft||e.type==E::Resized)spin=false;
            if(!active||!g.monitoring()||g.feedMode!=2||e.type==E::MouseButtonReleased||e.type==E::MouseLeft||e.type==E::Resized)tracking=false;
            if(!active)continue;
            if(e.type==E::KeyPressed){
                auto k=e.key.code;
                if(k==K::Escape&&g.monitoring()&&g.feedMode==2&&!g.w.won){g.feedMode=1;tracking=drag=right=false;continue;}
                if(k==K::Escape&&g.chart){g.chart=false;continue;}
                if(k==K::Escape&&g.review&&!g.pause&&!g.trace.open()){g.openBook(g.record);continue;}
                if(k==K::Escape){if(g.trace.open()&&!g.pause){g.study();right=drag=false;continue;}if(g.title){if(!g.menu)return 0;g.row=g.menu+1;g.menu=0;continue;}if(g.bench&&!g.pause)g.bench=false;else g.pause=!g.pause;right=drag=false;continue;}
                if(k==K::F11){
                    if(!full)normal=win.getSize();full=!full;right=drag=false;
                    create();active=true;clock.restart();break;
                }
                if(k==K::M){g.mute=!g.mute;save.options(g,true);g.say(g.mute?"声音已关":"声音已开");continue;}
                if(k==K::F4){g.rich=!g.rich;save.options(g,true);g.say(g.rich?"精细反射":"流畅模式    /    关闭二次绘制");continue;}
                if(k==K::C){g.cinema=!g.cinema;save.options(g,true);g.say(g.cinema?"通关时切至观测窗":"通关时保留当前视角");continue;}
                if(g.chart){
                    if(k==K::J)g.chart=false;
                    if(k==K::Up||k==K::Left)g.page(-1);
                    if(k==K::Down||k==K::Right)g.page(1);
                    if(k==K::Enter)g.playRecord();
                    continue;
                }
                if(g.title){
                    if(k==K::J){g.openBook(g.record);right=drag=false;continue;}
                    int n=!g.menu?6:g.menu==2?8:4;
                    if(k==K::Up||k==K::Down)g.row=(g.row+(k==K::Up?n-1:1))%n;
                    if(k==K::L){begin(1,true,false);g.study();continue;}
                    if(k==K::X){begin(4,true,false);continue;}
                    if(k==K::P){begin(0,true,false);continue;}
                    if(k==K::D){g.menu=3;g.row=0;}
                    if(k==K::N){g.menu=0;g.row=1;menu(1);}
                    if(k==K::Enter||((k==K::Left||k==K::Right)&&g.menu==2&&g.row<7)){
                        if(!menu(k==K::Left?-1:1))return 0;
                    }
                    continue;
                }
                if(g.pause&&k==K::Enter){if(g.review)g.openBook(g.record);else{persist();title();}continue;}
                if(!g.pause&&k==K::L){right=drag=false;g.study();continue;}
                if(g.trace.open()){
                    if(g.pause)continue;
                    if(k==K::Q&&g.trace.routes.size()>1)g.trace.branch();
                    if(k==K::Space)g.trace.play();
                    if(k==K::Right||k==K::Left)g.trace.seek(g.trace.cursor+(k==K::Right?1:-1));
                    continue;
                }
                if(g.review){
                    if(k==K::Enter||k==K::J)g.openBook(g.record);
                    if(k==K::F2)g.ui=!g.ui;
                    continue;
                }
                if(k==K::J&&!g.pause&&g.w.won){
                    int i=Logbook::entry(g.w);persist();title();g.openBook(i);continue;
                }
                if(!g.pause&&g.w.won&&g.w.room==3&&k==K::X){persist();begin(4,true,false);continue;}
                if(g.w.won&&k==K::Enter){
                    right=drag=false;
                    if(g.w.room>=3){persist();title();}
                    else {g.next();persist();}
                    continue;
                }
                if(k==K::R){
                    if(g.resetAsk>0){g.reset();persist();right=drag=false;}
                    else{g.resetAsk=2.5f;g.ui=true;g.pause=false;g.say(g.demo?"再次按 R 从头演示":"再次按 R 重置本章，保留章节解锁");}
                    continue;
                }
                if(g.pause)continue;
                if(g.w.room==4){
                    if(k==K::E)g.ping();
                    if(k==K::Q)g.toggle();
                    if(k==K::H){g.hints=(g.hints+1)%4;g.stamp=0;g.ui=true;}
                    if(k==K::F2)g.ui=!g.ui;
                    if(k==K::Tab){g.swap();right=drag=false;}
                    if(k==K::F){g.view.top=true;g.view.dist=16.65f;g.view.orbit=-72;g.view.tilt=54;drag=right=false;}
                    continue;
                }
                if(k==K::F5){g.angles=!g.angles;g.ui=true;continue;}
                if(!g.w.room){
                    if(k==K::Enter){g.chapter(1);persist();drag=right=false;}
                    if(k==K::Tab){g.swap();drag=right=false;}
                    if(k==K::E){g.interact();drag=right=false;}
                    if(k==K::F&&!g.bench)g.faceFront();
                    if(k==K::F2)g.ui=!g.ui;
                    continue;
                }
                if(g.bench&&(k==K::F||k==K::B||k==K::G||k==K::T))continue;
                if(k==K::V){g.link();right=drag=false;}
                if(k==K::Z)g.revert();
                if(k==K::Left||k==K::Right)g.remember();
                if(k==K::Tab){g.swap();drag=right=false;}
                if(k==K::I){g.inspect();drag=right=false;}
                if(k==K::B&&g.walking()){g.feedMode=g.feedMode?0:1;drag=false;}
                if(k==K::T){g.focus();drag=right=false;}
                if(k==K::G&&g.walking()){g.feedMode=g.feedMode==1?2:1;g.ui=true;drag=false;}
                if(k==K::F){g.faceFront();drag=right=false;}
                if(k==K::F2)g.ui=!g.ui;
                if(k==K::F3){g.ui=true;g.debug=!g.debug;}
                if(k==K::Q){g.toggle();}
                if(k==K::Space){g.level();}
                if(k==K::E){g.interact();right=drag=false;}
                if(k==K::H){g.hints=(g.hints+1)%4;g.stamp=0;g.ui=true;}
            }
            if(g.chart){
                if(spin&&e.type==E::MouseMoved){
                    g.planetYaw=std::remainder(g.planetYaw+(e.mouseMove.x-prev.x)*.0054f,2*pi);
                    prev={e.mouseMove.x,e.mouseMove.y};
                }
                if(e.type==E::MouseWheelScrolled)g.page(e.mouseWheelScroll.delta<0?1:-1);
                if(e.type==E::MouseButtonPressed){
                    if(e.mouseButton.button==sf::Mouse::Right)g.chart=false;
                    if(e.mouseButton.button==sf::Mouse::Left){
                        auto z=win.getSize();float u=std::min(z.x/1280.f,z.y/720.f);
                        if(u<=0)continue;
                        float x=e.mouseButton.x/u-(z.x/u-1280)*.5f,y=e.mouseButton.y/u-(z.y/u-720)*.5f;
                        if(x>54&&x<425&&y>=173&&y<493)g.record=int((y-173)/64);
                        else if(x>=60&&x<=412&&y>=526&&y<=585)g.playRecord();
                        else if(x>1085&&y<=100)g.chart=false;
                        else{
                            int hit=g.whichSatellite(x,y);
                            if(hit>=0)g.record=hit;
                            else if(hypotf(x-845,y-330)<246){spin=true;prev={e.mouseButton.x,e.mouseButton.y};}
                        }
                    }
                }
                continue;
            }
            if(g.title){
                bool click=e.type==E::MouseButtonPressed&&e.mouseButton.button==sf::Mouse::Left;
                if(click||e.type==E::MouseMoved){
                    auto size=win.getSize();float s=std::min(size.x/1280.f,size.y/720.f);
                    if(s<=0)continue;
                    float x=((click?e.mouseButton.x:e.mouseMove.x)-size.x*.072f)/s;
                    float y=((click?e.mouseButton.y:e.mouseMove.y)-size.y*.5f)/s+91;
                    if(click&&!g.menu&&x>=0&&x<348&&y>=-37&&y<0){
                        if(x<222)begin(4,true,false);else g.openBook(g.record);
                        continue;
                    }
                    if(x>=0&&x<348&&y>=0&&int(y/(g.menu==2?42:53))<(!g.menu?6:g.menu==2?8:4)&&fmodf(y,g.menu==2?42.f:53.f)<(g.menu==2?37:45)){
                        g.row=int(y/(g.menu==2?42:53));if(click&&!menu(x<269?-1:1))return 0;
                    }
                }
                continue;
            }
            if(g.pause)continue;
            if(g.trace.open()){
                if(e.type==E::MouseWheelScrolled)g.trace.seek(g.trace.cursor+(e.mouseWheelScroll.delta<0?1:-1));
                if(e.type==E::MouseButtonPressed){
                    if(e.mouseButton.button==sf::Mouse::Right)g.study();
                    else if(e.mouseButton.button==sf::Mouse::Left){
                        auto sz=win.getSize();float u=std::min(sz.x/1280.f,sz.y/720.f);
                        if(u<=0)continue;
                        float x=e.mouseButton.x/u,y=(float(sz.y)-e.mouseButton.y)/u;
                        if(y>51&&y<122){
                            int stop=int(std::round((x-96)/(sz.x/u-192)*g.trace.count()));
                            if(stop<=0){g.trace.cursor=0;g.trace.clock=0;g.trace.playing=true;}
                            else g.trace.seek(stop-1);
                        }
                        else g.trace.play();
                    }
                }
                continue;
            }
            if(g.review)continue;
            if(e.type==E::MouseWheelScrolled&&g.view.top)
                g.view.dist=std::clamp(g.view.dist-e.mouseWheelScroll.delta,8.f,28.f);
            if(e.type==E::MouseButtonPressed){
                prev={e.mouseButton.x,e.mouseButton.y};
                if(e.mouseButton.button==sf::Mouse::Right)right=true;
                if(e.mouseButton.button==sf::Mouse::Left){
                    auto window=win.getSize();float unitScale=std::min(window.x/1280.f,window.y/720.f);
                    if(unitScale<=0)continue;
                    if(g.w.room==4){drag=!g.w.won;continue;}
                    if(g.bench){drag=true;g.remember();continue;}
                    if(!g.w.room){if(g.nearby())g.interact();continue;}
                    if(g.monitoring()&&hud.feedReady&&g.feedMode==2&&!g.w.won){
                        float x=prev.x/unitScale,y=prev.y/unitScale;
                        auto panel=g.feedRect(window.x/unitScale,window.y/unitScale);
                        bool over=panel.contains(x,y)||g.closeRect(window.x/unitScale,window.y/unitScale).contains(x,y);
                        if(over&&y>=panel.top+34){tracking=true;drag=right=false;g.remember();}
                        else g.feedMode=1;
                        continue;
                    }
                    if(g.monitoring()&&hud.feedReady&&g.feedRect(window.x/unitScale,window.y/unitScale).contains(prev.x/unitScale,prev.y/unitScale)){
                        g.feedMode=g.feedMode==1?2:1;drag=false;continue;
                    }
                    Ray r=g.camera().pointer(float(prev.x),float(prev.y),float(win.getSize().x),float(std::max(1u,win.getSize().y)));
                    Part p=g.pick(r);drag=p==Steer||p==SteerB;
                    if(drag&&g.w.room==3&&!g.remote)g.chosen=p==Steer?1:2;
                    if(p==Filter)g.toggle();
                    if(p==Handle)g.interact();
                    if(p==Steer&&g.w.room==1)g.say("左右拖动调镜    /    空格切换高度");
                    if(drag)g.remember();
                }
            }
            if(e.type==E::MouseButtonReleased){
                if(e.mouseButton.button==sf::Mouse::Right)right=false;
                if(e.mouseButton.button==sf::Mouse::Left)drag=false;
            }
            if(e.type==E::MouseMoved){
                sf::Vector2i p{e.mouseMove.x,e.mouseMove.y};auto delta=p-prev;prev=p;
                if(tracking&&g.closeUp()){
                    auto z=win.getSize();float scale=std::min(z.x/1280.f,z.y/720.f);
                    if(scale>0)g.turn(delta.x/scale*g.sensitivity*.2f*(K::isKeyPressed(K::LShift)?.008f:.052f));
                }
                else if(right)g.look(float(delta.x),float(delta.y));
                else if(drag&&g.w.room==4&&!g.w.won){float rate=K::isKeyPressed(K::LShift)?.0017f:.011f;g.w.lens.slide(rate*delta.x,rate*.38f*delta.y);}
                else if(drag)g.turn(delta.x*g.sensitivity*.2f*(K::isKeyPressed(K::LShift)?.017f:.116f));
            }
        }
        if(!active||!win.hasFocus()||!win.getSize().x||!win.getSize().y){sf::sleep(sf::milliseconds(48));continue;}
        auto held=[](K::Key k){return K::isKeyPressed(k)?1.f:0.f;};
        int roomBefore=g.w.room;
        bool wonBefore=g.w.won,openBefore=g.w.lens.open,foundBefore=g.w.lens.found,scanBefore=g.scanned;
        int checkpointBefore=g.saved.stage;
        sum+=dt;
        while(sum>=1.f/60){
            g.step(1.f/60,held(K::W)-held(K::S),held(K::D)-held(K::A),
                (held(K::Right)-held(K::Left))*(held(K::LShift)?3.f:23.f),
                (held(K::Down)-held(K::Up))*(held(K::LShift)?.115f:.72f));
            sum-=1.f/60;
        }
        if(g.w.room==4&&(wonBefore!=g.w.won||openBefore!=g.w.lens.open||foundBefore!=g.w.lens.found||scanBefore!=g.scanned))persist();
        if(roomBefore==0&&g.w.room==1){persist();right=drag=false;}
        auto progress=Memory::take(g.w);
        if(!g.demo&&!g.title&&progress.stage!=checkpointBefore&&(progress.stage||g.w.player.x< -1.85f)){
            persist();
            if(progress.stage==2&&g.w.room==1)g.say("桥锁已扣合    /    检查点已保存");
        }
        if(!g.pause)tm+=dt;
        auto sz=win.getSize();g.aspect=float(sz.x)/std::max(1u,sz.y);
        auto c=g.camera();
        auto xy=sf::Mouse::getPosition(win);
        g.hovering=(!g.title&&!g.view.inspect&&xy.x>=0&&xy.y>=0&&unsigned(xy.x)<sz.x&&unsigned(xy.y)<sz.y)?
            g.pick(c.pointer(float(xy.x),float(xy.y),float(sz.x),float(sz.y))):None;
        audio.pump(g);gpu->detailed=g.rich;
        if(!g.chart)gpu->render(win,g.displayed(),c,g.view.top,tm);
        hud.paint(win,g,*gpu,fps);win.display();
    }
    return 0;
}catch(const std::exception&e){MessageBoxA(nullptr,e.what(),"Eclipse Well",MB_ICONERROR|MB_OK);return 1;}
