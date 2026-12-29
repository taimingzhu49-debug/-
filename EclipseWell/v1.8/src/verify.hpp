#pragma once
#include "play.hpp"
#include "feedback.hpp"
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
            gpu.detailed=g.rich;gpu.render(target,g.displayed(),g.camera(),g.view.top,tm);
            hud.paint(target,g,gpu);target.display();
            if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL error");
        };
        auto shot=[&](std::string name){
            draw(0);
            auto img=target.getTexture().copyToImage();
            if(!img.saveToFile(name+".png"))throw std::runtime_error("Cannot save frame");
            out<<name<<"  motor "<<g.w.path.motor<<" low "<<g.w.path.L<<" high "<<g.w.path.U<<std::endl;
        };
        bool ok=true;Logbook sample;
        auto check=[&](bool pass,const char* txt){out<<(pass?"OK  ":"FAIL  ")<<txt<<std::endl;ok=ok&&pass;};
        {
            Score audio; Play p; short buf[1024];
            auto runAudio=[&](int blocks){
                int peak=0;
                while(blocks--){
                    audio.render(p,buf,512);
                    for(short v:buf)peak=std::max(peak,std::abs(int(v)));
                }
                return peak;
            };
            p.music=p.effects=0;
            check(runAudio(12)==0,"no noise floor with music off");
            for(int i=0;i<120;++i){p.w.player.z+=.032f;runAudio(1);}
            check(audio.stepIndex==3,"distance-driven cadence");
            runAudio(160);check(runAudio(50)==0,"footsteps stop at rest");
            p.w.player=World{}.player;runAudio(2);check(audio.stepIndex==3,"teleport does not cause a footstep");
            p.stepsLevel=0;runAudio(20);audio.preview(2);
            check(runAudio(84)==0,"independent footstep mute");
            p.effects=7;runAudio(8);audio.preview(3);
            check(runAudio(20)>500,"mechanical cue preview audible");
            p.mute=true;runAudio(12);audio.preview(3);
            check(runAudio(30)==0,"master mute silences generated cues");
            p.mute=false;p.pause=true;audio.preview(2);p.stepsLevel=10;check(runAudio(30)==0,"pause silence");
            p.pause=false;p.volume=p.effects=p.music=10;audio.preview(1);
            int peak=runAudio(130);
            check(peak>1000&&peak<31000,"mix within signed PCM range");
            Checkpoint probe;
            probe.file=std::filesystem::current_path()/"audio-test"/"slot.dat";
            probe.options(p,true);Play copy;probe.options(copy,false);
            check(copy.music==10&&copy.stepsLevel==10&&copy.effects==10,"mixer settings saved and loaded");
            std::ofstream(probe.file.parent_path()/"settings.dat")<<"4 7 1 0 0";
            Play legacy;probe.options(legacy,false);
            check(legacy.volume==4&&legacy.sensitivity==7&&legacy.mute&&!legacy.rich&&legacy.music==5,"legacy five-field preferences load");
        }
        auto wait=[&](int n,float walk=0,float angle=0){for(int i=0;i<n;++i)g.step(1.f/60,walk,0,angle);};
        check(hud.skyReady,"orbital sky shader loaded");
        g.openBook(0);wait(48);shot("chart-new");check(!g.playRecord(),"undiscovered memories stay locked");
        g=Play{};g.cinema=true;g.title=true;g.row=1;wait(30);shot("title-HD");
        g.menu=2;g.row=0;shot("options-HD");g.menu=3;shot("chapters-HD");g.menu=0;g.start(false);wait(35);
        g.toggle();g.revert();check(!g.w.withdrawn,"undo filter");
        g.stamp=0;shot("start-HD");
        {
            Play backup=g;
            g.study();auto& t=g.trace;
            check(t.open()&&t.routes.size()==2&&t.count()==2,"splitter makes two independent routes");
            wait(470,1,23);shot("trace-winch");
            check(t.done()&&t.current().end==Winch&&t.current().energy==.5f,"trace stops at half-power winch");
            check(g.w.player.x==backup.w.player.x&&g.w.rig.yaw==backup.w.rig.yaw&&g.w.bridge==0&&g.elapsed==backup.elapsed,"trace freezes game clock, movement and devices");
            t.branch();t.seek(1);wait(5);shot("trace-split");
            check(t.count()==3&&t.current().end==Mirror&&t.amount()==1,"branch retargets mirror");
            t.seek(900);t.play();wait(10);check(t.cursor==0&&t.playing,"replay after final node");
            t.play();float before=t.clock;wait(50);check(t.clock==before,"trace pause");
            g.study();check(!g.trace.open()&&g.camera().eye.x==backup.camera().eye.x,"return to exact camera");
            g=backup;
        }
        auto pick=[&](V pos){
            auto cam=g.view.camera(g.w);V p=cam.project(pos,1920,1080);
            return g.pick(cam.pointer(p.x,p.y,1920,1080));
        };
        check(pick(g.w.rig.plate())==Filter&&pick(g.w.rig.mirror())==Steer,"camera picking");
        g.swap();g.toggle();wait(190);
        check(g.w.bridge==1&&g.w.path.L==0,"crossing extended");
        shot("bridge-HD");g.swap();g.view.yaw=0;g.view.pitch=0;
        wait(197,1);
        {Play x;x.saved=Memory::take(g.w);x.ready=true;x.start(true);
        check(x.saved.stage==1&&x.w.nearLock()&&!x.w.latched&&x.w.bridge==1,"restore far bank brake before latch");}
        g.interact();wait(100);
        Memory locked=Memory::take(g.w);
        check(g.w.latched&&g.w.path.L==1,"on-foot latch unlocks direct beam");
        g.toggle();g.swap();g.level();wait(100);
        check(g.w.path.U==0&&!g.w.won,"unmodified aim misses upper sensor");
        g.debug=true;shot("blocked-HD");g.study();wait(600);shot("trace-wall");check(g.trace.current().end==Wall,"occluder reported before upper ring");g.study();wait(64,0,23.f);wait(15);shot("path-HD");
        check(g.w.path.U>.47f&&g.w.path.L==.5f&&!g.w.won,"both rings active, charging");
        g.debug=false;wait(285);
        check(g.w.won&&g.w.dawn==1,"dawn after sustained power");
        check(g.view.inspect==3&&!g.view.top,"switch to observatory on completion");
        g.inspect();wait(197,-1);g.view=View{};shot("finish-HD");
        g.inspect();draw(2);g.inspect();draw(2);g.inspect();wait(20);shot("observatory-HD");g.inspect();
        check(g.w.won&&g.view.inspect==0,"inspection camera round trip");
        g.ready=true;g.saved=Memory::take(g.w);
        Checkpoint test;test.file=std::filesystem::current_path()/"verify-slot.dat";
        check(test.write(g.saved)&&test.read().stage==3,"write and read isolated completion record");
        sample.take(g.w,false);
        g.saved=test.read();g.start(true);
        check(g.w.won&&g.view.inspect==3&&g.w.path.U>.4f,"resume completed observation");
        g.next();wait(49);shot("garden-HD");
        check(g.w.room==2&&g.w.net.upstream==.475f&&g.w.net.white==.50f,"relay 01 into 02");
        g.faceFront();wait(196,1);check(g.w.player.x<.59f,"closed frost gate");
        g.reset();g.swap();g.debug=true;wait(33);shot("spectrum-HD");g.study();wait(500);check(g.trace.routes.size()==2&&g.trace.route().band==1,"two spectral traces");g.trace.branch();g.trace.seek(1);wait(12);shot("trace-blue");check(g.trace.current().end==Entry&&g.trace.route().band==2&&g.w.net.filter==0,"preview blue without changing wheel");g.study();
        g.toggle();wait(28,0,-23.f);wait(116);
        check(g.w.path.L>.23f&&g.w.net.door==1,"red index and powered door");shot("red-HD");
        g.interact();check(!g.w.net.pin,"remote valve prohibited");
        g.faceFront();wait(203,1);g.interact();wait(10);
        check(g.w.net.pin&&g.w.player.x>2.7f,"walk to valve and pin");
        g.swap();g.toggle();wait(51,0,23.f);wait(11);
        check(g.w.path.U>.23f&&g.w.net.door==1&&!g.w.won,"blue pump and lock");
        shot("pump-HD");wait(250);check(g.w.won,"rain completion");
        sample.take(g.w,false);g.next();wait(35);shot("orbit-HD");
        check(g.w.room==3&&g.w.net.rain().U>.23f,"relay 02 into 03");
        g.swap();g.toggle();wait(67,0,-23);wait(90);
        check(g.w.path.U==0&&!g.w.won,"blue beam intercepted before pilot");g.study();wait(350);shot("trace-shutter");check(g.trace.current().end==Wall&&g.trace.route().band==2,"blue route ends on moving gate");g.study();
        g.toggle();wait(34,0,-23);wait(105);
        check(g.w.path.U>.22f&&g.w.path.motor>.44f&&g.w.net.shutter==1,"red pilot retracts barrier");
        g.debug=true;shot("pilot-HD");
        g.link();g.toggle();wait(23);
        check(g.w.path.U>0&&g.w.path.U<.18f,"attenuated blue below holding threshold");
        g.toggle();wait(66);
        check(!g.w.path.U&&g.w.path.motor>.44f,"live upstream filter interrupts downstream blue");
        shot("remote-HD");g.study();wait(430);
        check(g.trace.room==2&&g.remote&&g.w.room==3,"remote view analyzes upstream without jumping chapters");
        g.study();g.toggle();wait(22);shot("restore-HD");g.link();wait(18);
        check(g.w.path.U>.22f,"remote recovery");
        g.remember();wait(80,0,23);wait(10);
        check(g.w.path.U>.22f&&g.w.path.L>.44f&&g.w.path.motor==0&&!g.w.won,"blue holds gate while red transfers");
        shot("joined-HD");wait(285);check(g.w.won&&g.w.dawn==1,"three-room completion");shot("final-HD");sample.take(g.w,false);check(sample.count()==3,"log three real chapter alignments");g.study();wait(360);g.trace.branch();wait(350);
        check(g.w.won&&g.trace.current().end==Collector,"won route can be studied");g.study();
        auto cleared=Memory::take(g.w);cleared.unlocked=3;
        check(test.write(cleared)&&test.read().room==3,"chapter persistence");
        g.saved=test.read();g.start(true);check(g.w.won&&g.w.path.U>.22f,"final observatory reload");
        g=Play{};g.ready=true;g.saved=locked;g.start(true);wait(45);check(g.w.latched&&g.w.path.L==1&&g.w.player.x>2,"resume at mechanical latch");
        g.rich=false;draw(3);g.rich=true;draw(4);check(!g.w.won,"quality preserves state");
        g.reset();check(g.w.bridge==0&&!g.w.won&&!g.view.top,"reset");
        g=Play{};g.start(false);wait(44);g.focus();wait(8);g.look(11,4);
        check(g.panTime==0&&g.walking()&&hud.feedReady,"interruptible focus and live feed");
        g.feedMode=2;wait(16);
        check(hud.closeReady&&g.closeUp()&&g.instrument().power==.5f&&g.instrument().need==.75f,"close view of underpowered winch");
        shot("live-winch");
        {auto prev=g;wait(17,1);check(g.feedMode==1&&g.zoomFeed==0,"walking collapses expanded monitor");g=prev;}
        g.feedMode=1;
        g.toggle();wait(99);shot("guide-bridge");wait(80);
        g.faceFront();wait(39);shot("lane-bridge");wait(197,1);g.focus();wait(72);shot("guide-lock");
        check(g.atHandle()&&g.walking(),"bridge aligned from entry");
        g.interact();wait(95);g.focus();wait(80);shot("guide-split");
        g.toggle();wait(38);
        check(std::string(g.instrument().reason)=="镜面低于上层方孔","aim distinguishes height before rotation");
        g.level();wait(86);g.focus();wait(45);
        wait(22,0,23);shot("guide-mirror");g.feedMode=2;wait(16);shot("guide-zoom");
        check(g.closeUp()&&g.instrument().power==0&&std::string(g.instrument().reason)=="光斑落在孔外的挡板上","occlusion does not register as a hit");
        auto r=g.feedRect(1280,720),detail=g.closeRect(1280,720);
        check(r.left>36&&r.left+r.width<detail.left&&detail.left+detail.width<1244&&detail.top+detail.height<610,"dual display fits above controls");
        wait(42,0,23);wait(18);shot("live-high");check(g.instrument().power>.4f,"high port sees actual split energy");g.feedMode=1;wait(16);shot("guide-hit");wait(214);
        check(g.walking()&&g.w.won&&g.monitoring(),"well cleared without forced camera");
        g.next();wait(50);g.toggle();wait(28,0,-23);wait(120);
        g.faceFront();wait(48);shot("lane-gate");wait(203,1);g.interact();wait(16);g.toggle();g.focus();wait(87);shot("guide-prism");g.feedMode=2;wait(16);shot("live-prism");
        check(g.instrument().band==2&&g.foldsBack()&&g.instrument().power==0,"close view detects internal reflection");
        g.feedMode=1;g.study();wait(15);
        {int total=-1;for(int j=0;j<g.trace.count();j++)if(g.trace.at(j).end==Total)total=j;
        check(total>0,"total internal reflection present on reconstructed route");
        g.trace.seek(total);shot("trace-internal");}g.study();check(g.foldsBack()&&g.backlight==1,"total internal reflection visible in feed");
        wait(26,0,23);wait(30);shot("guide-align");g.feedMode=2;wait(25,0,23);wait(16);shot("live-pump");check(g.instrument().power>=.18f,"pump signal");wait(84);check(g.walking()&&g.w.won,"garden on foot");
        g.next();wait(34,0,-23);wait(40);shot("guide-shutter");g.feedMode=2;wait(48);shot("live-gate");
        check(g.instrument().band==2&&g.instrument().power==0,"gate monitors next receiver");
        g.toggle();wait(67,0,-23);wait(21);shot("live-blue");check(g.instrument().band==1&&g.w.path.U>=.18f,"handoff follows red after blue");g.feedMode=1;wait(16);shot("guide-blue");
        g.toggle();g.feedMode=2;wait(80,0,23);wait(15);shot("live-dual");
        check(g.closeUp()&&g.w.path.L>=.36f&&g.w.path.U>=.18f,"simultaneous red and blue readings before victory");wait(105);check(g.walking()&&g.w.won,"dawn on foot");
        g=Play{};g.tutorial();wait(50);shot("00-wake");
        g.study();check(!g.trace.open(),"no path before power");g.interact();g.turn(-14);wait(5);
        check(!g.w.lever&&g.w.path.parts.empty()&&g.w.rig.yaw==4,"power off and distant actions refused");
        wait(55,1);g.interact();wait(67,1);wait(20);shot("01-station");
        g.interact();wait(52);shot("02-turn");
        g.w.move(X*7);check(g.w.player.x<4.36f,"closed gate prevents crossing");
        check(g.bench&&g.w.path.parts.size()==2&&g.w.path.U==0,"bench active, beam misses");
        auto origin=g.w.player;
        wait(47,1,-23);wait(8);shot("03-reflection");
        {float charge=g.w.stable;g.study();wait(240,1,23);check(g.bench&&g.trace.current().end==High&&g.w.stable==charge&&!g.w.latched,"study on bench freezes receiver hold");g.study();}
        check(g.w.path.U>.9f&&!g.w.latched&&len(g.w.player-origin)<.0001f,"target hit without walking, below hold threshold");
        g.turn(10);wait(3);check(g.w.stable==0,"lost signal resets timer");g.turn(-10);wait(170);
        check(!g.bench&&g.w.bridge==1&&g.w.latched,"airlock released, walk restored");shot("04-door");
        wait(126,1);check(g.w.room==1&&g.w.player.x< -9,"walking into first chapter");
        g=Play{};g.tutorial();g.chapter(1);check(g.w.room==1&&!g.bench&&!g.w.lever&&g.w.path.parts.size()>0,"skip tutorial to fresh chapter");
        for(int room=1;room<=3;room++){
            g.chapter(room);
            g.w.player=room==1?V{-6.6f,1.72f,0}:room==2?V{-4.3f,1.72f,-4.45f}:V{-5.35f,1.72f,-3.55f};
            if(room==1){g.level();g.w.latched=true;}
            if(room==2)g.toggle();
            wait(125);
            g.interact();wait(42);
            check(g.bench&&g.blend==1.f,"nearby calibration entry");
            shot("bench-"+std::to_string(room));
            if(room==2){g.toggle();wait(3);shot("bench-blue");}
            g.interact();wait(42);
            check(!g.bench&&g.blend==0.f,"calibration exit to first person");
        }
        g=Play{};
        g=Play{};g.observatory();wait(37);shot("afterglow-start");
        auto cam=g.camera();auto ctr=g.w.lens.center();
        check(cam.project(ctr+X,1280,720).x>cam.project(ctr,1280,720).x&&cam.project(ctr+Z,1280,720).y>cam.project(ctr,1280,720).y,"default camera matches arrow keys");
        check(g.w.room==4&&g.w.lens.hits<5&&g.w.path.parts.size()==15,"five separate rays cross both lens caps");
        auto adjust=[&](float x,float z){
            auto& l=g.w.lens;
            for(int f=0;f<400;++f){
                if(fabsf(l.x-x)<.0001f&&fabsf(l.z-z)<.0001f)break;
                g.step(1.f/60,0,0,std::clamp((x-l.x)*60/.105f,-23.f,23.f),std::clamp((z-l.z)*60,-.72f,.72f));
            }
        };
        g.toggle();adjust(-3.7f,0);wait(78);
        check(!g.w.lens.open&&g.w.lens.hits==5&&g.w.path.U==0,"wrong wavelength cannot trigger near port");
        g.toggle();adjust(-4.81f,0);wait(12);shot("afterglow-near");
        g.study();wait(400);check(!g.w.lens.open&&g.trace.routes.size()==5&&g.trace.count()==3,"five selectable routes and frozen hold");
        g.trace.branch();g.trace.seek(1);shot("afterglow-snells");g.study();
        adjust(-3.17f,0);check(g.w.lens.hold==0,"defocus resets hold");
        adjust(-4.81f,0);wait(108);check(g.w.lens.open&&g.w.lens.drop==1,"near receiver retracts");
        auto first=g;
        g.ping();wait(106);shot("echo-scan");
        check(g.scanned&&!g.w.lens.found&&!g.w.won,"scan reveals a clue but never triggers the port");
        g.recordState();
        Logbook resumed;
        check(test.storeBook(g.book)&&test.loadBook(resumed)&&resumed.pending&&resumed.lens.open&&resumed.scanned,"independent bonus checkpoint");
        g=Play{};g.book=resumed;g.resumeBonus();check(g.w.room==4&&g.w.lens.drop==1&&g.scanned&&g.w.lens.x==first.w.lens.x,"resume at far target");
        g.toggle();adjust(1.06f,.60f);wait(85);
        check(g.w.won&&!g.w.lens.found,"optional chamber normal ending");shot("afterglow-sun");sample.take(g.w,false);
        g=first;adjust(-.07f,-.60f);wait(65);
        check(!g.w.won&&g.w.lens.found,"opposite port receives amber echo");shot("afterglow-echo");g.recordState();
        check(test.storeBook(g.book)&&test.loadBook(resumed)&&resumed.lens.found,"preserve captured echo");
        g=Play{};g.book=resumed;g.resumeBonus();check(g.w.lens.found&&!g.w.won,"restore hidden route before final signal");
        g.toggle();adjust(1.06f,.6f);wait(85);
        check(g.w.won&&g.w.lens.found,"echo stored before daybreak");wait(165);
        check(g.w.won&&g.w.lens.found&&g.w.dawn==1,"optional chamber secret ending");shot("afterglow-stars");sample.take(g.w,false);
        g.reset();check(!g.w.lens.found&&!g.w.lens.open&&g.demo&&g.w.room==4,"challenge reset");
        g.swap();wait(34);shot("afterglow-walk");
        check(test.storeBook(sample)&&test.loadBook(resumed)&&resumed.count()==5&&!resumed.pending,"reload all 5 logs");
        g=Play{};g.book=resumed;g.openBook(4);wait(50);shot("chart-full");
        bool validPoints=true;
        for(int i=0;i<5;i++){V v=g.satellite(i);validPoints&=g.whichSatellite(v.x,v.y)==i;}
        check(validPoints&&g.whichSatellite(800,40)<0,"select each orbit marker and reject blank sky");
        auto reference=g.book;
        for(int entry=0;entry<5;entry++){
            g.openBook(entry);
            bool started=g.playRecord();wait(175,1,23);
            check(started&&g.review&&g.w.won&&g.w.room==std::min(entry+1,4)&&g.w.dawn==1,"rebuild ending with original optics");
            g.recordState();
            check(g.book.mask==reference.mask&&!g.book.pending&&g.book.records[entry].x==reference.records[entry].x,"read-only replay");
            if(entry==4)shot("chart-replay");
            g.study();check(g.trace.open(),"trace inside reconstructed log");g.study();
        }
        g.openBook(4);g.page(1);check(g.record==0&&g.chart&&g.w.room==1,"archive back and wraparound");
        {Checkpoint prior,latest;
         auto temp=std::filesystem::current_path()/("fixture-"+std::to_string(GetTickCount64()));
         prior.file=temp/"campaign15.dat";latest.file=temp/"campaign16.dat";
         Memory a;a.stage=2;a.yaw=9;
         check(prior.write(a)&&latest.read().yaw==9,"read previous build if new slot absent");
         a.yaw=-6;check(latest.write(a)&&latest.read().yaw==-6&&prior.read().yaw==9,"new campaign cannot overwrite 1.5");
        }
        g=Play{};g.demo=true;g.w.won=true;g.recordState();check(!g.book.mask,"practice excluded from log");
        {auto bad=sample;bad.records[0].yaw=400;Logbook prior=sample;
         check(test.storeBook(bad)&&!test.loadBook(prior)&&prior.records[0].yaw==sample.records[0].yaw,"reject damaged record without partial load");
         test.storeBook(sample);}
        g=Play{};
        {
            Checkpoint save;auto dir=std::filesystem::current_path()/("compat-"+std::to_string(GetTickCount64()));
            Memory x;x.stage=2;x.yaw=3;save.file=dir/"campaign16.dat";
            check(save.write(x),"write legacy checkpoint fixture");save.file=dir/"campaign18.dat";
            check(save.read().yaw==3,"read 1.6 in absence of 1.7");
            save.file=dir/"campaign17.dat";x.yaw=8;save.write(x);
            save.file=dir/"campaign18.dat";check(save.read().yaw==8,"prefer 1.7 progress");
            x.yaw=-2;save.write(x);save.file=dir/"campaign17.dat";check(save.read().yaw==8,"old profile unchanged");
            {std::ofstream f(dir/"orbit16.dat");sample.write(f);}
            Logbook b;check(save.loadBook(b)&&b.count()==5,"1.6 archive readable");
            {std::ofstream f(dir/"orbit17.dat");Logbook{}.write(f);}
            check(save.loadBook(b)&&b.count()==0,"prefer 1.7 archive");
            check(save.storeBook(sample)&&save.loadBook(b)&&b.count()==5,"new independent archive");
        }
        for(int id:{1,2,3}){
        g.chapter(id);
        out<<"Chamber "<<id<<": ";
        std::vector<float> dt;
        for(int i=0;i<75;i++){
            sf::Clock clock;
            g.look(1.2f,0);wait(1);draw(i*.016f);glFinish();
            if(i>=15)dt.push_back(clock.getElapsedTime().asSeconds()*1000.f);
        }
        std::sort(dt.begin(),dt.end());
        out<<"60 rotating offscreen frames, milliseconds. median "<<dt[30]<<" p95 "<<dt[56]<<" max "<<dt.back()<<std::endl;
        }
        for(auto s:{sf::Vector2u{960,540},sf::Vector2u{1280,800},sf::Vector2u{2560,1440},sf::Vector2u{3840,2160}}){
            if(!target.create(s.x,s.y,sf::ContextSettings(24)))throw std::runtime_error("resize");
            g.swap();draw(2);
            out<<s.x<<" x "<<s.y<<" "; check(target.getSize()==s,"resize and swap camera");
        }
        g=Play{};g.chapter(1);g.feedMode=2;wait(17);draw(1);
        check(g.closeUp()&&g.instrument().power==.5f,"4K dual feed and GPU state");
        return ok?0:12;
    }catch(std::exception&e){out<<e.what()<<std::endl;return 10;}
}
}
