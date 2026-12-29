#pragma once
#include "trace.hpp"
#include "logbook.hpp"
#include <cstdio>
namespace arc{
enum Part{None,Filter,Steer,Handle,SteerB};
struct Memory{
    int stage=0;
    bool filter=false,raised=false;
    float yaw=-8;
    int room=1,unlocked=1;
    Network net;
    static Memory take(const World& w){
        if(w.room>1){
            Memory m;m.room=w.room;m.stage=w.won?3:(w.room==2&&w.net.pin?2:1);m.net=w.net;return m;
        }
        return {w.won?3:w.latched?2:(w.player.x>=1.84f&&w.bridge>=1?1:0),w.withdrawn,w.raised,w.rig.yaw};
    }
};
struct Play{
    Memory saved;
    bool cinema=false,demo=false;
    World w;View view;
    bool pause=false,debug=false,mute=false,ui=true;
    int soundReset=0;
    int hints=0,chosen=1,menu=0,row=0,unlocked=1,volume=6,sensitivity=5,music=5,stepsLevel=6,effects=7;
    bool remote=false;
    View local;
    std::array<float,4> prevNet{};
    bool garden()const{return w.room==2||remote;}
    Trace trace;
#include "log_controls.inl"
    float aspect=16.f/9;
    World displayed()const{
        World x=w;
        if(remote){x.room=2;x.path=w.net.rain();x.dawn=x.path.U>.18f?1.f:0.f;}
        if(trace.open())trace.illuminate(x);
        return x;
    }
    void study(){
        if(trace.open()){trace=Trace{};fade=.18f;return;}
        if(title||pause)return;
        trace.begin(displayed(),garden()?w.net.filter:w.room==3?chosen:0);
        if(!trace.open()){say("先接通电源，再按 L 追光");return;}
        fade=.18f;resetAsk=0;hovering=None;
    }
    void link(){
        if(w.room!=3||w.won)return;
        dismiss();if(!remote){local=view;view=View{};view.top=true;view.dist=23.1f;}
        else view=local;
        panTime=0;remote=!remote;fade=.32f;stamp=0;hovering=None;
    }
    void visit(int id,const Network& input,bool restore=false){
        chart=review=scanned=false;sweep=0;trace=Trace{};dismiss();if(feedMode==2)feedMode=1;zoomFeed=backlight=panTime=victoryWait=0;hovering=None;++soundReset;Network copy=input;
        w=World{};w.room=id;view=View{};title=pause=remote=debug=false;
        chosen=1;reversible=false;ui=true;elapsed=stamp=resetAsk=0;hints=0;fade=.4f;
        if(id==1)return;
        w.net=copy;
        if(id==2){
            view.dist=23.1f;
            w.player={-9.34f,1.72f,-4.45f};view.yaw=29;view.pitch=5;
            if(restore&&w.net.pin){w.player={2.91f,1.72f,-4.48f};view.yaw=76;w.net.door=1;}
        }else{
            view.dist=22.6f;w.player={-9.44f,1.72f,0};view.yaw=0;view.pitch=7;
            if(!restore&&!w.net.pin){w.net.pin=true;w.net.prism=9;w.net.filter=2;}
            w.net.door=1;
        }
        w.tick(0);
    }
    void observatory(){
        visit(1,Network{});demo=true;w.room=4;
        w.player={-7.45f,1.72f,3.95f};view.yaw=-25;view.pitch=2;
        view.top=true;view.dist=16.65f;view.orbit=-72;view.tilt=54;
        w.tick(0);
    }
    void chapter(int id){
        if(id==4){observatory();return;}
        if(!id){tutorial();return;}
        Network init{};
        if(id==1){visit(1,init);return;}
        if(id==2){init.upstream=w.room==1&&w.won?w.path.U:.475f;init.white=w.room==1&&w.won?w.path.L:.50f;}
        if(id==3&&w.room==2&&w.won)init=w.net;
        init.shutter=0;init.red=4;init.blue=4;visit(id,init);
    }
    void next(){if(w.won&&w.room<3)chapter(w.room+1);}
    #include "guide.inl"
    #include "bench.inl"
    void faceFront(){
        if(remote)link();
        if(!walking()){view=View{};fade=.23f;}
        if(feedMode==2)feedMode=1;
        pan(w.room==1&&w.player.x>1&&phase()!=2?180.f:0.f,-7);axial=true;
    }
    bool title=false,ready=false,rich=true;
    float elapsed=0,fade=0,resetAsk=0;
    Part hovering=None;
    std::array<float,3> undo{};
    bool reversible=false;
    void remember(){prevNet={w.net.prism,w.net.red,w.net.blue,float(w.net.filter)};undo={float(w.withdrawn),float(w.raised),w.rig.yaw};reversible=true;}
    void revert(){
        if(!w.won && reversible){
            w.net.prism=prevNet[0];w.net.red=prevNet[1];w.net.blue=prevNet[2];w.net.filter=int(prevNet[3]);
            w.withdrawn=undo[0]>0;w.raised=undo[1]>0;w.rig.yaw=undo[2];reversible=false;
            say("已撤销上次光学调整");
        }
    }
    Camera camera()const{
        if(trace.open())return trace.camera(aspect);
        if(w.room==4&&view.top){
            V aim{-1.33f,1.80f,.19f};
            return {aim-heading(view.orbit)*(view.dist*cosf(rad(view.tilt)))+Y*(view.dist*sinf(rad(view.tilt))),aim,2.29f*std::min(1.f,aspect/1.75f)};
        }
        if(title)return View::opening(elapsed);
        return remote?view.camera(displayed()):stationView(view.camera(w));
    }
    void checkpoint(){
        w=World{};w.player={2.82f,1.72f,lane};
        w.bridge=1;
        w.latched=saved.stage>=2;w.lever=w.rig.sink=float(w.latched);
        w.withdrawn=saved.filter;w.rig.slide=float(w.withdrawn);
        w.raised=saved.raised;w.rig.lift=float(w.raised);w.rig.yaw=saved.yaw;
        w.tick(0);
        view=View{};view.yaw=177;view.pitch=5;
        if(saved.stage==3&&w.path.L>=.4f&&w.path.U>=.4f){
            w.won=true;w.dawn=1;w.stable=1.2f;view.inspect=3;
        }
        reversible=false;
    }
    void start(bool resume){
        panTime=victoryWait=0;hints=0;hovering=None;
        if(resume&&ready&&saved.room>1){
            visit(saved.room,saved.net,true);
            if(saved.stage==3){w.dawn=1;w.won=true;view.inspect=3;}
        }else if(resume&&ready)checkpoint();
        else {view=View{};w=World{};}
        title=false;pause=false;fade=.43f;stamp=0;elapsed=0;
    }
    float stamp=0;
    std::string message;
    void say(std::string s){stamp=2.5f;message=s;}
    void reset(){int id=w.room;chapter(id);saved={};resetAsk=0;}
    void toggle(){if(w.won)return;
        if(w.room==4){w.lens.blue=!w.lens.blue;w.lens.hold=w.lens.echo=0;w.tick(0);stamp=0;return;}
        if(garden()){remember();w.net.filter=(w.net.filter+1)%3;stamp=0;return;}
        if(w.room==3){chosen=3-chosen;stamp=0;return;}
        if(!w.won){remember();w.withdrawn=!w.withdrawn;}}
    void level(){if(w.room!=1)return;if(!w.won){remember();w.raised=!w.raised;}}
    void turn(float d){
        if(w.room==4){if(!w.won)w.lens.slide(d*.105f,0);return;}
        if(!w.room){if(bench&&!w.latched&&w.lever)w.rig.yaw=std::clamp(w.rig.yaw+d,-20.f,7.f);return;}
        if(w.won)return;
        if(garden()){w.net.prism=std::clamp(w.net.prism+d,-14.f,16.f);return;}
        if(w.room==3){float& a=chosen==1?w.net.red:w.net.blue;a=std::clamp(a+d,-36.f,36.f);return;}
        if(!w.won)w.rig.yaw=std::clamp(w.rig.yaw+d,-35.f,35.f);}
    void interact(){
        if(!w.room||bench||nearby()){calibrate();return;}
        if(view.inspect){say("按 I 返回步行视角后操作");return;}
        if(view.top){say("切回步行视角，在对岸扳动锁柄");return;}
        if(w.room==3){say("用 Q 选择镜面，V 接入温室");return;}
        if(w.room==2){
            if(w.net.pin)say("水阀已锁紧");
            else if(len(w.player-crank)<2.1f&&w.player.x>1.79f&&w.net.door>=1){w.net.pin=true;say("阀门已锁定，可以切换至蓝光");}
            else say("通过红光闸，靠近黄铜手轮");return;
        }
        if(w.latched){say("机械锁已扣合");return;}
        if(w.nearLock())w.latch();
        else say(w.bridge<1?"桥面尚未展开":"走到对岸的黄铜锁柄旁");
    }
    void swap(){dismiss();victoryWait=panTime=0;if(remote){link();return;}view.inspect=0;view.top=!view.top;stamp=0;fade=.23f;}
    void inspect(){dismiss();victoryWait=panTime=0;if(remote)link();view.top=false;view.inspect=(view.inspect+1)%4;stamp=0;fade=.20f;}
    void look(float x,float y){
        if(bench||blend>0)return;
        victoryWait=panTime=0;x*=sensitivity*.2f;y*=sensitivity*.2f;
        if(view.inspect)return;
        if(view.top){
            view.orbit=std::remainder(view.orbit+x*.27f,360.f);
            view.tilt=std::clamp(view.tilt+y*.23f,26.f,83.f);
        }else{
            view.yaw=std::remainder(view.yaw+x*.24f,360.f);
            view.pitch=std::clamp(view.pitch-y*.19f,-78.f,78.f);
        }
    }
    void step(float dt,float ahead,float strafe,float rotation,float lateral=0){
        if(pause)return;
        if(trace.open()){trace.advance(dt);fade=std::max(0.f,fade-dt);return;}
        elapsed+=dt;
        if(title)return;
        fade=std::max(0.f,fade-dt);resetAsk-=dt;
        stamp-=dt;
        if(review){
            w.dawn=sat(w.dawn+dt*.38f);
            if(w.room==4&&view.top)view.orbit=-72+9*sinf(elapsed*.34f);
            return;
        }
        if(ahead||strafe){if(feedMode==2&&walking())feedMode=1;if(panTime>0&&axial)updatePan(2);else panTime=0;}
        updatePan(dt);
        blend=towards(blend,bench?1.f:0.f,dt*1.84f);
        if(!bench&&!blend&&!view.top&&!view.inspect){
            V v=heading(view.yaw)*ahead+heading(view.yaw+90)*strafe;
            if(len(v)>.01f)w.move(unit(v)*(dt*3.62f));
        }
        if(w.room==4){
            auto& l=w.lens;bool open=l.open,found=l.found;
            if(sweep>0){
                sweep=std::max(0.f,sweep-dt);
                if(sweep<1.03f&&!scanned)scanned=true;
                if(!sweep)say("北冕站    /    我们还在等最初的光。");
            }
            if(!w.won)l.slide(rotation*dt*.105f,lateral*dt);
            w.tick(dt);
            if(open!=l.open){say("近靶解锁    /    远靶上线，横向导轨已释放");hints=0;}
            if(found!=l.found)say("暗环已唤醒    /    收到失联观测站的信号");
            return;
        }
        int previous=phase();bool before=w.won;
        turn(rotation*dt);w.tick(dt);
        if(!w.room){
            if(w.latched&&w.bridge>=.7f)bench=false;
            if(w.player.x>5.45f)chapter(1);
            return;
        }
        if(w.won)bench=false;
        zoomFeed=towards(zoomFeed,feedMode==2?1.f:0.f,dt*4.8f);
        backlight=towards(backlight,foldsBack()?1.f:0.f,dt*2.4f);
        if(previous!=phase())hints=0;
        if(victoryWait>0){
            if(!cinema||ahead||strafe||view.inspect||remote)victoryWait=0;
            else if((victoryWait-=dt)<=0){view.top=false;view.inspect=3;debug=false;panTime=0;fade=.32f;}
        }
        if(!before&&w.won){
            if(remote)link();
            if(!demo)unlocked=std::max(unlocked,std::min(3,w.room+1));
            victoryWait=cinema?2.35f:0.f;hints=0;stamp=0;
        }
    }
    Part pick(Ray r)const{
        if(!w.room||w.room==4||bench)return None;
        float t=farT;Part part=None;
        auto offer=[&](float d,Part p){if(d<t){t=d;part=p;}};
        if(w.room>1){
            if(garden()){
                offer(boxHit(r,{prismOrigin-V{1.36f,.96f,1.45f},prismOrigin+V{1.36f,.96f,1.45f}}),Steer);
                offer(disc(r,{-6.5f,2,-2.3f},X,.71f),Filter);
                offer(boxHit(r,{crank-V{.42f,.7f,.24f},crank+V{.42f,.7f,.24f}}),Handle);
            }else for(int b:{1,2})offer(disc(r,Network::pivot(b),w.net.face(b),.88f),b==1?Steer:SteerB);
            return part;
        }
        for(auto b:gate)offer(boxHit(r,b),None);
        offer(boxHit(r,lintel),None);
        auto check=[&](V p,V d,Part i){offer(boxHit(r,{p-d,p+d}),i);};
        check(w.rig.plate()-Y*.29f,{.51f,.82f,.48f},Filter);
        check(w.rig.mirror(),{.63f,.64f,.73f},Steer);
        check({-5,3.2f,1.08f},{.32f,2.93f,.19f},Steer);
        check(lock,{.38f,.59f,.37f},Handle);
        check(w.rig.winch(),{.16f,.67f,.69f},None);
        check({-8.4f,1.4f,0},{.72f,.51f,.55f},None);
        return part;
    }
    int phase()const{
        if(w.won)return 5;
        if(w.room>1){
            if(w.stable>0)return 4;
            if(w.room==2)return w.net.pin?3:w.net.door>=1?2:w.path.L>=.18f?1:0;
            return w.net.rain().U<.18f?0:w.path.U>.18f?3:w.path.motor>.36f?2:1;
        }
        if(w.latched)return w.path.L>=.4f && w.path.U>=.4f?4:3;
        if(w.bridge>=1)return 2;
        return w.withdrawn?1:0;
    }
    std::string tip()const{
        if(stamp>0)return message;
        if(nearby()&&!hints)return "E    进入光学校准台    /    近看完整光路";
        if(w.won)return w.room==1?"日蚀井已复明    /    Enter   前往雨谱":w.room==2?"水泵已启动    /    Enter   前往回昼":"夜面温室已收到第一缕光    /    Enter   返回主菜单";
        if(garden()){
            if(remote)return "上游光路实时联动    /    观察右侧回传数据";
            if(!w.net.pin&&len(w.player-crank)<2.1f&&w.player.x>1.79f)return view.top?"Tab  切至步行，操作手轮":"E   锁紧水阀";
            if(hints&&w.net.pin)return hints==1?"蓝环比红环更靠外。":hints==2?"蓝光在玻璃中偏折更多。":"切至蓝光，向右转棱镜，让光斑落在蓝环内。";
            if(phase()==2)return view.top?"Tab   切至步行，通过左侧闸门":"F   朝向通道，穿过闸门去找黄铜手轮";
            if(hints)return hints==1?"分光状态下单色的能量不够。":hints==2?"先借助红光，让门保持打开。":"按 Q 切到红光，向左调节棱镜，瞄准红环。";
            if(hovering==Steer)return "左拖旋转三棱镜";if(hovering==Filter)return "单击切换滤轮";
            return elapsed<6?"温室检修录    /    红光化霜，蓝光送水。":"";
        }
        if(w.room==3){
            if(phase()==0)return w.net.rain().U>0?"蓝光过弱    /    V   接入温室，检查减光滤轮":"蓝光中断    /    按 V 接入上游，检查棱镜和滤轮";
            if(hints&&phase()==1)return hints==1?"蓝光被闸板挡住了。":hints==2?"红光可以先借给左侧的小环。":"选红镜，向左转到红环发亮。";
            if(hints&&phase()==2)return hints==1?"蓝路通了，别急着转动红镜。":hints==2?"蓝光能接替红光维持闸门。":"选蓝镜，向左调到中央集光器。";
            if(hints&&phase()==3)return "现在可以将红光也移向中央。";
            if(hovering==Steer||hovering==SteerB)return "左拖调节这面镜子";
            return elapsed<6?"守夜记录    /    两束光共用一座日晷。":"";
        }
        if(view.inspect==1)return "光源    /    按 I 查看升降镜";
        if(view.inspect==2)return "升降镜    /    按 I 查看全景";
        if(w.won&&view.inspect==3)return "双环已同步    /    I   返回步行      Tab   回看光路      R   重玩";
        if(view.inspect==3)return "观测窗    /    按 I 返回步行";
        if(w.won)return view.top?"日蚀井已复明    ·    按 Tab 回到步行视角":"按 I 近看设备和全景    ·    R 再次体验";
        if(!view.top&&w.nearLock()&&!w.latched)return "E    扳下桥锁";
        if(phase()==4)return "双环供能达标，保持稳定";
        if(!hints){
            if(elapsed<5&&!view.top&&!w.withdrawn&&!w.latched)return "检修日志    /    卷扬机还差四分之一的光。";
            if(elapsed>=75&&elapsed<84)return "按 H 获取提示，再按一次展开细节";
            if(hovering==Filter)return w.withdrawn?"单击   /   插回分束片":"单击   /   移出分束片";
            if(hovering==Steer)return "左拖调镜    ·    空格升降";
            if(hovering==Handle)return view.top?"Tab  回到对岸附近操作锁柄":"靠近黄铜手柄后按 E";
            if(phase()==2)return view.top?"Tab   返回步行，去对岸检查桥锁":"F  归正方向    /    沿白桥走到对岸";
            if(w.latched&&w.rig.sink<1)return "桥锁已扣合，取光器正在下沉";
            return "";
        }
        if(phase()==1)return "等待桥面完全展开。";
        if(hints==2){
            if(phase()==0)return "分束片平分了光。卷扬机需要四分之三。";
            if(phase()==2)return "只有现场锁住浮桥，卷扬机才能让出光路。";
            if(w.withdrawn)return "两只光环各自只需要四成光。";
            if(!w.raised)return "反射光和上层方孔必须处在同一高度。";
            return "升降镜绕竖轴转动，光斑随方位角左右移动。";
        }
        if(phase()==0)return hints==1?"卷扬机的灯环还差一段。":"按 Q 移开分束片，让整束光照到卷扬机。";
        if(phase()==2)return hints==1?"对岸有个黄铜锁柄。":"切回步行，沿左侧白桥过井。在锁柄旁按 E。";
        if(w.withdrawn)return hints==1?"低位接收器已得到足够的光。":"按 Q 插回分束片，把剩余的光引向上方。";
        if(!w.raised)return hints==1?"留意挡板上的光斑高度。":"按空格升起反射镜，让光斑与高孔平齐。";
        return hints==1?"沿着上层光束，找到光被挡住的位置。":"用左右方向键让光穿过上层方孔，按住 Shift 可微调。";
    }
};
}
#include "hud.hpp"
