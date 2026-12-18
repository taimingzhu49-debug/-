#include "View.h"

#include <SFML/System/Sleep.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>
#include <string>
#include "Feedback.h"

namespace {
std::filesystem::path executableDirectory(const char* argument) {
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    const auto count = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (count && count < path.size()) {
        path.resize(count);
        return std::filesystem::path(path).parent_path();
    }
#endif
    return std::filesystem::path(argument).parent_path();
}
}

int main(int argc, char** argv) {
#ifdef _WIN32
    // Prevent desktop bitmap scaling from blurring the entire SFML window.
    SetProcessDPIAware();
#endif
    using namespace room3d;
    const std::string title = u8"光线密室 3D · 长夜复明";
    const auto caption = sf::String::fromUtf8(title.begin(), title.end());
    sf::RenderWindow window(sf::VideoMode(windowWidth, windowHeight), caption, sf::Style::Default);
    window.setView(fittedView(window.getSize()));
    constexpr unsigned frameLimit = 60;
    window.setFramerateLimit(frameLimit);
    bool fullscreen = false;
    sf::Vector2u windowedSize = window.getSize();

    Session session;
    const auto saveFile=progressFile();
    session.progress=loadProgress(saveFile);
    if (session.progress.best[session.stage()]) session.progress.current=session.progress.next(session.stage());
    Room room{campaign[session.stage()]};
    Camera camera=defaultCamera(room);
    View view;
    if (!view.ready()) return 1;
    const auto artDirectory=executableDirectory(argc ? argv[0] : "")/"art";
    auto pendingArt=std::async(std::launch::async, readViewArt, artDirectory);
    Feedback sounds;
    enum class Screen { Home, Chapters, Play, Ending, Voyage };
    Voyage v;
    const auto voyageFile=saveFile.empty()?std::filesystem::path{}:saveFile.parent_path()/"voyage.txt";
    v.load(voyageFile);
    Screen screen=Screen::Home, previous=Screen::Home;
    bool aiming=false, orbiting=false;
    int focus=session.stage();
    sf::Vector2f previousMouse;
    sf::Clock clock, endingClock;
    const auto pointer = [&](int x,int y) {
        const auto size=window.getSize();
        return size.x>1 && size.y>1 ? window.mapPixelToCoords({x,y}) : sf::Vector2f{-1,-1};
    };
    const auto sound=[&](Cue cue) {
        if (session.progress.sound) sounds.play(cue);
    };
    const auto toggleSound=[&] {
        session.progress.sound=!session.progress.sound;
        if (session.progress.sound) sound(Cue::Select);
        else sounds.stop();
        saveProgress(saveFile,session.progress);
    };
    const auto navigate=[&](Screen next) {
        aiming=orbiting=false;
        if(screen==Screen::Voyage) v.save(voyageFile);
        if (next==Screen::Chapters) {
            previous=screen;
            focus=session.stage();
        }
        screen=next;
        clock.restart();
    };
    const auto start=[&](int i) {
        session.start(i);
        room=Room{campaign[i]};
        room.update();
        camera=defaultCamera(room);
        view.resetAnimation();
        navigate(Screen::Play);
        sound(Cue::Enter);
        saveProgress(saveFile,session.progress);
    };
    const auto next=[&] {
        if (session.progress.completed()==6) {
            endingClock.restart();
            navigate(Screen::Ending);
            sound(Cue::Clear);
        }
        else start(session.progress.next(session.stage()));
    };
    const auto select=[&](int i) {
        if (i<0 || i>=room.opticCount() || i==session.selected) return;
        session.selected=i;
        sound(Cue::Select);
    };
    const auto inspect=[&] {
        switch (camera.focus) {
            case CameraFocus::Overview: camera={104,24,4.45f,CameraFocus::Optic}; break;
            case CameraFocus::Optic: camera={56,22,4.1f,CameraFocus::Emitter}; break;
            case CameraFocus::Emitter: camera=defaultCamera(room); break;
        }
    };
    const auto assist=[&] {
        session.assist(room);
        aiming=false;
    };
    const auto launchVoyage=[&] {
        navigate(Screen::Voyage);
        sound(Cue::Enter);
    };
    const auto click=[&](sf::Vector2f pos) {
        const auto hit=[&](sf::IntRect r){return sf::FloatRect(r).contains(pos);};
        if (screen==Screen::Ending) {
            if (hit(endingButton)) navigate(Screen::Home);
            return;
        }
        if (screen==Screen::Home) {
            if (hit(enterButton)) {
                if (session.inProgress) navigate(Screen::Play);
                else start(session.stage());
            } else if (hit(selectButton)) navigate(Screen::Chapters);
            else if (hit(menuSound)) toggleSound();
            else if (hit(voyageButton)) launchVoyage();
            return;
        }
        if (screen==Screen::Chapters) {
            if (hit(backButton)) navigate(previous);
            else for (int i=0;i<int(campaign.size());++i) {
                if (hit(chapterRect(i))) {start(i);break;}
            }
            return;
        }
        if(screen==Screen::Voyage) {
            if(hit(homeVoyage)) navigate(Screen::Home);
            else if(v.done) {
                if(hit(againVoyage)) v=Voyage{};
            } else if(hit(modeSwitch)) v.swapView();
            else if(hit(voyageHelp)) v.hints=!v.hints;
            else if(hit(restartZone)) v.resetZone();
            else if(hit(autoAim)) {
                if(v.hints) v.calibrate(v.selected);
                else v.hints=true;
            } else {
                for(int i=0;i<3;++i) if(hit(roomTab(i))) {
                    if(v.reached(i)) {v.overhead=true; v.choose(i);}
                    return;
                }
                for(int i=0;i<Voyage::count(v.zone);++i) if(hit(opticTab(i))) {
                    v.selected=Voyage::first(v.zone)+i;
                    return;
                }
                if(pos.y>76 && pos.y<642 && !(pos.y>474 && pos.x>861) && !(pos.y>518 && pos.x<414)) {
                    const int id=view.pickVoyage(v,pos);
                    if(id>=0) v.selected=id;
                    aiming=true;
                }
            }
            return;
        }
        if (hit(chaptersButton)) navigate(Screen::Chapters);
        else if (hit(soundButton)) toggleSound();
        else if (hit(resetButton)) start(session.stage());
        else if (hit(hintButton)) {
            if (session.reviewing) {session.reviewing=false; session.finished=true;}
            else if (!session.finished) session.hints=!session.hints;
        }
        else if (hit(inspectButton)) inspect();
        else if (hit(cameraButton)) camera=defaultCamera(room);
        else if (session.finished) {
            if (hit(nextButton)) next();
            else if (hit(replayButton)) start(session.stage());
            else if (hit(reviewButton)) {session.finished=false;session.reviewing=true;}
        } else if (session.hints && hit(alignButton)) assist();
        else if (room.spectrum() && hit(swapButton)) room.filtersSwapped=!room.filtersSwapped;
        else if (room.interlock() && session.selected==0 && hit(slideLeft)) room.slideMirror(-.1f);
        else if (room.interlock() && session.selected==0 && hit(slideRight)) room.slideMirror(.1f);
        else if (hit(sceneBounds)) {
            select(view.pick(room,pos));
            aiming=true;
        } else if (room.opticCount()==2) {
            for (int i=0;i<2;++i) if (hit(mirrorButtons[i])) select(i);
        }
    };
    using Key=sf::Keyboard;
    const auto keyAction=[&](sf::Keyboard::Key key) {
        if (key==Key::Escape) {
            if (screen==Screen::Home) window.close();
            else navigate(screen==Screen::Chapters?previous:Screen::Home);
            return;
        }
        if (screen==Screen::Ending) {
            if (key==Key::Enter) navigate(Screen::Home);
            return;
        }
        if(screen==Screen::Home && key==Key::X) {launchVoyage();return;}
        if(screen==Screen::Voyage) {
            if(v.done) {
                if(key==Key::R) v=Voyage{};
                if(key==Key::Enter) navigate(Screen::Home);
                return;
            }
            if(key==Key::F) {v.yaw=0;v.pitch=-5;v.choose(v.zone);}
            if(key==Key::Tab) {v.swapView();aiming=orbiting=false;}
            if(key==Key::Num1) v.selected=Voyage::first(v.zone);
            if(key==Key::Num2 && v.zone>0) v.selected=Voyage::first(v.zone)+1;
            if(key==Key::H) v.hints=!v.hints;
            if(key==Key::G) v.calibrate(v.selected);
            if(key==Key::R) v.resetZone();
            if(key==Key::Left || key==Key::Right) v.turn(key==Key::Right?.25f:-.25f,0);
            if(key==Key::Down || key==Key::Up) v.turn(0,key==Key::Up?.25f:-.25f);
            return;
        }
        if (key==Key::C && screen!=Screen::Chapters) {navigate(Screen::Chapters);return;}
        if (screen==Screen::Chapters) {
            if (key==Key::Enter) start(focus);
            if (key==Key::Left) focus=(focus+5)%6;
            if (key==Key::Right) focus=(focus+1)%6;
            if (key==Key::Up || key==Key::Down) focus=(focus+3)%6;
            if (key>=Key::Num1 && key<=Key::Num6) start(key-Key::Num1);
            return;
        }
        if (screen==Screen::Home) {
            if (key==Key::Enter) {
                if (session.inProgress) navigate(Screen::Play);
                else start(session.stage());
            }
            return;
        }
        if (key==Key::R) {start(session.stage());return;}
        if (key==Key::F1) {start(int(Scenario::Relay));return;}
        if (key==Key::F2) {start(int(Scenario::Interlock));return;}
        if (key==Key::I) inspect();
        if (key==Key::H && !session.finished) {
            if (session.reviewing) {session.reviewing=false; session.finished=true;}
            else session.hints=!session.hints;
        }
        if (session.finished) {
            if (key==Key::Enter) next();
            return;
        }
        if (key==Key::Num1 || key==Key::Numpad1) select(0);
        if (key==Key::Num2 || key==Key::Numpad2) select(1);
        if (key==Key::G) assist();
        if (key==Key::F && room.spectrum()) room.filtersSwapped=!room.filtersSwapped;
        if (key==Key::A || key==Key::D) room.slideMirror(key==Key::A ? -.05f:.05f);
        if (key==Key::Left || key==Key::Right) room.rotate(session.selected,key==Key::Left ? -.5f:.5f,0);
        if (key==Key::Up || key==Key::Down) room.rotate(session.selected,0,key==Key::Up ? .5f:-.5f);
    };
    while (window.isOpen()) {
        sf::Event event;
        for (int count=0; count<128 && window.pollEvent(event); ++count) {
            if (event.type==sf::Event::Closed) {window.close();break;}
            if (event.type==sf::Event::Resized) {
                window.setView(fittedView({event.size.width,event.size.height}));
                aiming=orbiting=false;
            } else if (event.type==sf::Event::LostFocus) {
                aiming=orbiting=false;
            } else if (event.type==sf::Event::KeyReleased && event.key.code==Key::F11) {
                if (!fullscreen) windowedSize=window.getSize();
                fullscreen=!fullscreen;
                window.create(fullscreen ? sf::VideoMode::getDesktopMode() :
                              sf::VideoMode(windowedSize.x,windowedSize.y),
                              caption,fullscreen ? sf::Style::Fullscreen:sf::Style::Default);
                window.setView(fittedView(window.getSize()));
                window.setFramerateLimit(frameLimit);
                aiming=orbiting=false;
                break;
            } else if (event.type==sf::Event::KeyPressed || event.type==sf::Event::KeyReleased) {
                const auto key=event.key.code;
                const bool repeats=(key>=Key::Left && key<=Key::Down) || key==Key::A || key==Key::D;
                if (repeats==(event.type==sf::Event::KeyPressed)) keyAction(key);
            } else if (event.type==sf::Event::MouseButtonPressed) {
                previousMouse=pointer(event.mouseButton.x,event.mouseButton.y);
                if (event.mouseButton.button==sf::Mouse::Left) click(previousMouse);
                if(event.mouseButton.button==sf::Mouse::Right && screen==Screen::Voyage && !v.done)
                    orbiting=true;
                if (event.mouseButton.button==sf::Mouse::Right && screen==Screen::Play)
                    orbiting=sf::FloatRect(sceneBounds).contains(previousMouse);
            } else if (event.type==sf::Event::MouseButtonReleased) {
                if (event.mouseButton.button==sf::Mouse::Left) {
                    if (screen==Screen::Play && aiming && session.hints && !session.finished && room.nearSolution(session.selected)) {
                        room.align(session.selected);
                        session.assisted=true;
                    }
                    aiming=false;
                }
                if (event.mouseButton.button==sf::Mouse::Right) orbiting=false;
            } else if (event.type==sf::Event::MouseMoved) {
                const auto pos=pointer(event.mouseMove.x,event.mouseMove.y);
                const auto delta=pos-previousMouse;
                if(screen==Screen::Voyage) {
                    if(orbiting && !v.done) {
                        if(v.overhead) {
                            v.orbit=std::remainder(v.orbit-delta.x*.40f,360.f);
                            v.elevation=std::clamp(v.elevation+delta.y*.35f,21.f,82.f);
                        } else {
                            v.yaw=std::remainder(v.yaw+delta.x*.29f,360.f);
                            v.pitch=std::clamp(v.pitch-delta.y*.24f,-73.f,73.f);
                        }
                    } else if(aiming) v.turn(delta.x*.21f,-delta.y*.21f);
                    previousMouse=pos;
                    continue;
                }
                if (aiming && !session.finished) {
                    if (room.interlock() && !session.selected && Key::isKeyPressed(Key::LShift))
                        room.slideMirror(delta.x*.015f);
                    else room.rotate(session.selected,delta.x*.30f,-delta.y*.30f);
                }
                if (orbiting) {
                    camera.azimuth=std::remainder(camera.azimuth-delta.x*.45f,360.f);
                    camera.elevation=std::clamp(camera.elevation+delta.y*.35f,8.f,80.f);
                }
                if (screen==Screen::Chapters) {
                    for (int i=0;i<6;++i) if (sf::FloatRect(chapterRect(i)).contains(pos)) focus=i;
                }
                previousMouse=pos;
            } else if(event.type==sf::Event::MouseWheelScrolled && screen==Screen::Voyage && v.overhead) {
                v.radius=std::clamp(v.radius-event.mouseWheelScroll.delta,10.f,23.f);
            } else if (event.type==sf::Event::MouseWheelScrolled && screen==Screen::Play) {
                if (sf::FloatRect(sceneBounds).contains(pointer(event.mouseWheelScroll.x,event.mouseWheelScroll.y))) {
                    const bool overview=camera.focus==CameraFocus::Overview;
                    camera.radius=std::clamp(camera.radius-event.mouseWheelScroll.delta*(overview?1.1f:.45f),
                                             overview?13.f:3.2f,overview?27.f:9.f);
                }
            }
            if (!window.isOpen()) break;
        }
        if (!window.isOpen()) break;
        if (pendingArt.valid() && pendingArt.wait_for(std::chrono::seconds(0))==std::future_status::ready) {
            try { view.applyArt(pendingArt.get()); }
            catch (const std::exception&) { /* The optics can run without background artwork. */ }
        }
        const float dt=std::min(.1f,clock.restart().asSeconds());
        if (window.getSize().x<2 || window.getSize().y<2) {sf::sleep(sf::milliseconds(70));continue;}
        const bool active=window.hasFocus();
        if (!active) sf::sleep(sf::milliseconds(60));
        const auto pixel=sf::Mouse::getPosition(window);
        const auto mouse=sf::Vector2i(pointer(pixel.x,pixel.y));
        if (screen==Screen::Home) view.drawMenu(window,session,mouse);
        else if(screen==Screen::Voyage) {
            if(active) {
                const bool wasDone=v.done;
                const int locks=int(v.unlocked[0])+int(v.unlocked[1]);
                const int zone=v.location();
                const auto held=[](Key::Key key){return Key::isKeyPressed(key)?1.f:0.f;};
                v.move(held(Key::W)-held(Key::S),held(Key::D)-held(Key::A),dt);
                v.update(dt);
                if(!wasDone && v.done) {sound(Cue::Clear);aiming=orbiting=false;v.save(voyageFile);}
                else if(locks<int(v.unlocked[0])+int(v.unlocked[1]) || zone!=v.location()) {
                    sound(Cue::Light);
                    v.save(voyageFile);
                }
            }
            view.drawVoyage(window,v,mouse,dt);
        }
        else if (screen==Screen::Ending) view.drawEnding(window,session,mouse,endingClock.getElapsedTime().asSeconds());
        else if (screen==Screen::Chapters) view.drawChapters(window,session,mouse,focus);
        else {
            const int lit=room.progress();
            room.update();
            if (room.progress()>lit) sound(Cue::Light);
            if (active && session.advance(room,dt)) {
                aiming=false;
                sound(Cue::Clear);
                saveProgress(saveFile,session.progress);
            }
            view.draw(window,room,camera,session,dt,mouse);
        }
        window.display();
    }
    if(screen==Screen::Voyage) v.save(voyageFile);
}
