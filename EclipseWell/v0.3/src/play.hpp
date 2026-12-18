#pragma once
#include "render.hpp"
#include <cstdio>
namespace arc{
enum Part{None,Filter,Steer,Handle};
struct Memory{
    int stage=0;
    bool filter=false,raised=false;
    float yaw=-8;
    static Memory take(const World& w){
        return {w.won?3:w.latched?2:(w.player.x>=1.84f&&w.bridge>=1?1:0),w.withdrawn,w.raised,w.rig.yaw};
    }
};
struct Play{
    Memory saved;
    bool cinema=true,demo=false;
    World w;View view;
    bool pause=false,debug=false,mute=false,ui=true;
    int hints=0;
    bool title=false,ready=false,rich=true;
    float elapsed=0,fade=0,resetAsk=0;
    Part hovering=None;
    std::array<float,3> undo{};
    bool reversible=false;
    void remember(){undo={float(w.withdrawn),float(w.raised),w.rig.yaw};reversible=true;}
    void revert(){
        if(!w.won && reversible){
            w.withdrawn=undo[0]>0;w.raised=undo[1]>0;w.rig.yaw=undo[2];reversible=false;
            say("已撤销上次光学调整");
        }
    }
    Camera camera()const{
        if(title)return View::opening(elapsed);
        return view.camera(w);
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
        if(resume&&ready)checkpoint();
        else {view=View{};w=World{};}
        title=false;pause=false;fade=.43f;stamp=0;elapsed=0;
    }
    float stamp=0;
    std::string message;
    void say(std::string s){stamp=2.5f;message=s;}
    void reset(){bool soundOff=mute,quality=rich,show=cinema,isolated=demo;*this=Play{};mute=soundOff;rich=quality;cinema=show;demo=isolated;}
    void toggle(){if(!w.won){remember();w.withdrawn=!w.withdrawn;}}
    void level(){if(!w.won){remember();w.raised=!w.raised;}}
    void turn(float d){if(!w.won)w.rig.yaw=std::clamp(w.rig.yaw+d,-35.f,35.f);}
    void interact(){
        if(view.inspect){say("按 I 返回步行视角后操作");return;}
        if(view.top){say("切回步行视角，在对岸扳动锁柄");return;}
        if(w.latched){say("机械锁已扣合");return;}
        if(w.nearLock())w.latch();
        else say(w.bridge<1?"桥面尚未展开":"走到对岸的黄铜锁柄旁");
    }
    void swap(){view.inspect=0;view.top=!view.top;stamp=0;fade=.23f;}
    void inspect(){view.top=false;view.inspect=(view.inspect+1)%4;stamp=0;fade=.20f;}
    void look(float x,float y){
        if(view.inspect)return;
        if(view.top){
            view.orbit=std::remainder(view.orbit+x*.27f,360.f);
            view.tilt=std::clamp(view.tilt+y*.23f,26.f,83.f);
        }else{
            view.yaw=std::remainder(view.yaw+x*.24f,360.f);
            view.pitch=std::clamp(view.pitch-y*.19f,-78.f,78.f);
        }
    }
    void step(float dt,float ahead,float strafe,float rotation){
        if(pause)return;
        elapsed+=dt;
        if(title)return;
        fade=std::max(0.f,fade-dt);resetAsk-=dt;
        stamp-=dt;
        if(!view.top&&!view.inspect){
            V v=heading(view.yaw)*ahead+heading(view.yaw+90)*strafe;
            if(len(v)>.01f)w.move(unit(v)*(dt*3.62f));
        }
        bool before=w.won;
        turn(rotation*dt);w.tick(dt);
        if(!before&&w.won){
            if(cinema){view.top=false;view.inspect=3;debug=false;}hints=0;fade=.25f;stamp=0;
        }
    }
    Part pick(Ray r)const{
        float t=farT;Part part=None;
        auto offer=[&](float d,Part p){if(d<t){t=d;part=p;}};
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
        if(w.latched)return w.path.L>=.4f && w.path.U>=.4f?4:3;
        if(w.bridge>=1)return 2;
        return w.withdrawn?1:0;
    }
    std::string tip()const{
        if(stamp>0)return message;
        if(view.inspect==1)return "光源    /    按 I 查看升降镜";
        if(view.inspect==2)return "升降镜    /    按 I 查看全景";
        if(w.won&&view.inspect==3)return "双环已同步    /    I   返回步行      Tab   回看光路      R   重玩";
        if(view.inspect==3)return "观测窗    /    按 I 返回步行";
        if(w.won)return view.top?"日蚀井已复明    ·    按 Tab 回到步行视角":"按 I 近看设备和全景    ·    R 再次体验";
        if(!view.top&&w.nearLock()&&!w.latched)return "E    扳下桥锁";
        if(phase()==4)return "双环供能达标，保持稳定";
        if(!hints){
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
