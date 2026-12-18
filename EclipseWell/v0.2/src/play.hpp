#pragma once
#include "render.hpp"
#include <cstdio>
namespace arc{
enum Part{None,Filter,Steer,Handle};
struct Play{
    World w;View view;
    bool pause=false,debug=false,mute=false,ui=true;
    int hints=0;
    float stamp=0;
    std::string message;
    void say(std::string s){stamp=2.5f;message=s;}
    void reset(){bool soundOff=mute;*this=Play{};mute=soundOff;}
    void toggle(){if(!w.won)w.withdrawn=!w.withdrawn;}
    void level(){if(!w.won)w.raised=!w.raised;}
    void turn(float d){if(!w.won)w.rig.yaw=std::clamp(w.rig.yaw+d,-35.f,35.f);}
    void interact(){
        if(view.inspect){say("按 I 返回步行视角后操作");return;}
        if(view.top){say("切回步行视角，在对岸扳动锁柄");return;}
        if(w.latched){say("机械锁已扣合");return;}
        if(w.nearLock())w.latch();
        else say(w.bridge<1?"桥面尚未展开":"走到对岸的黄铜锁柄旁");
    }
    void swap(){view.inspect=0;view.top=!view.top;stamp=0;}
    void inspect(){view.top=false;view.inspect=(view.inspect+1)%4;stamp=0;}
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
        stamp-=dt;
        if(!view.top&&!view.inspect){
            V v=heading(view.yaw)*ahead+heading(view.yaw+90)*strafe;
            if(len(v)>.01f)w.move(unit(v)*(dt*3.62f));
        }
        turn(rotation*dt);w.tick(dt);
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
        if(view.inspect==3)return "观测窗    /    按 I 返回步行";
        if(w.won)return view.top?"日蚀井已复明    ·    按 Tab 回到步行视角":"按 I 近看设备和全景    ·    R 再次体验";
        if(!view.top&&w.nearLock()&&!w.latched)return "E    扳下桥锁";
        if(!hints)return phase()==2&&!view.top?"F  朝向对岸    /    沿白桥前往锁柄":"";
        if(phase()==0)return hints==1?"卷扬机的灯环还差一段。":"按 Q 移开分束片，让整束光照到卷扬机。";
        if(phase()==1)return "等待桥面完全展开。";
        if(phase()==2)return hints==1?"对岸有个黄铜锁柄。":"切回步行，沿左侧白桥过井。在锁柄旁按 E。";
        if(w.withdrawn)return hints==1?"低位接收器已得到足够的光。":"按 Q 插回分束片，把剩余的光引向上方。";
        if(!w.raised)return hints==1?"留意挡板上的光斑高度。":"按空格升起反射镜，让光斑与高孔平齐。";
        return hints==1?"沿着上层光束，找到光被挡住的位置。":"用左右方向键让光穿过上层方孔，按住 Shift 可微调。";
    }
};
struct HUD{
    sf::Font font;
    HUD(){
        if(!font.loadFromFile("C:/Windows/Fonts/msyh.ttc")&&!font.loadFromFile("C:/Windows/Fonts/simhei.ttf"))
            throw std::runtime_error("Chinese system font unavailable");
    }
    void paint(sf::RenderTarget&target,const Play&g,float fps=0){
        if(!g.ui&&!g.pause)return;
        const auto&w=g.w;
        float W=float(target.getSize().x),H=float(target.getSize().y);
        float u=std::clamp(std::min(W/1440,H/810),.73f,2.7f);
        target.setView(sf::View(sf::FloatRect(0,0,W,H)));
        sf::Color ink{243,244,231},muted{197,213,220},sun{255,198,111},cyan{105,237,247},base{5,15,25,212};
        auto rect=[&](float x,float y,float a,float b,sf::Color c){
            sf::RectangleShape r({a,b});r.setPosition(x,y);r.setFillColor(c);target.draw(r);
        };
        auto label=[&](const std::string&s,float x,float y,float size,sf::Color col,bool center=false){
            sf::Text t(sf::String::fromUtf8(s.begin(),s.end()),font,unsigned(roundf(size*u)));
            if(center)x-=t.getLocalBounds().width*.5f;
            t.setFillColor(col);t.setPosition(roundf(x),roundf(y));target.draw(t);
        };
        const char* objective[]={"恢复栈桥供能","栈桥正在展开","前往对岸锁定栈桥","同时点亮两座接收器","双路校准中","观测窗已开启"};
        int stage=g.phase();
        rect(24*u,24*u,286*u,78*u,base);
        rect(24*u,24*u,3*u,78*u,sun);
        label(g.view.inspect?"日蚀井    /    设备特写":g.view.top?"日蚀井    /    俯视检修":"日蚀井    /    步行探索",44*u,32*u,15,sun);
        label(objective[stage],44*u,56*u,21,ink);
        if(stage==4)rect(24*u,100*u,286*u*sat(w.stable/1.2f),3*u,cyan);
        auto readout=[&](float y,const char*s,float val,float mark){
            label(s,W-222*u,y,15,muted);
            rect(W-143*u,y+10*u,98*u,4*u,{62,80,90});
            rect(W-143*u,y+10*u,98*u*val,4*u,val>=mark?cyan:sun);
            rect(W-143*u+98*u*mark,y+6*u,u,12*u,ink);
        };
        rect(W-240*u,24*u,216*u,(w.latched?73:47)*u,base);
        if(!w.latched)readout(36*u,"卷扬机",w.path.motor,.75f);
        else{readout(35*u,"低位",w.path.L,.40f);readout(60*u,"高位",w.path.U,.40f);}
        if(g.view.top){
            V p=g.view.camera(w).project({w.player.x,.14f,w.player.z},W,H);
            sf::CircleShape spot(7*u);spot.setFillColor(cyan);spot.setOutlineColor(base);spot.setOutlineThickness(2*u);
            spot.setPosition(p.x-7*u,p.y-7*u);target.draw(spot);
            char info[100];snprintf(info,sizeof(info),"升降镜   %s   /   %+.1f°",w.raised?"高位":"低位",w.rig.yaw);
            rect(W-240*u,104*u,216*u,36*u,base);label(info,W-222*u,110*u,15,ink);
        }
        if(g.debug){
            float y=126*u;rect(24*u,y,330*u,(63+23*w.path.parts.size())*u,base);
            char t[168];snprintf(t,sizeof(t),"%.0f FPS     %.0f × %.0f    /    光段 %d",fps,W,H,int(w.path.parts.size()));
            if(fps<=0)snprintf(t,sizeof(t),"光路记录    %.0f × %.0f    /    光段 %d",W,H,int(w.path.parts.size()));
            label(t,38*u,y+9*u,15,cyan);
            const char* what[]={"舱体","遮光架","分束片","反射镜","取光器","低位环","高位环"};
            for(auto&s:w.path.parts){
                y+=23*u;snprintf(t,sizeof(t),"%s   %.3f   (%.2f, %.2f, %.2f)",what[s.end],s.energy,s.b.x,s.b.y,s.b.z);
                label(t,38*u,y+12*u,15,ink);
            }
            label("光量   /   命中点世界坐标 (m)",38*u,y+36*u,14,muted);
        }
        auto tip=g.tip();
        if(!tip.empty()){
            float a=std::min(560*u,W-12*u);rect((W-a)*.5f,H-127*u,a,43*u,base);label(tip,W*.5f,H-119*u,16,sun,true);
        }
        std::string help=g.view.top?"Tab 步行    右拖环视    滚轮缩放    Q 分束    空格升降    ← → 调镜    H 提示    Esc 暂停":
            "WASD 移动    右拖转头    Tab 俯视    Q 分束    空格升降    ← → 调镜    H 提示    Esc 暂停";
        if(g.view.inspect)help="I 下一机位    Tab 俯视    F2 隐藏界面    F3 光学数据    Esc 暂停";
        if(W<870*u)help="Tab 视角    Q 分束    空格升降    ← → 调镜    H 提示    Esc 暂停";
        float bar=std::min(856*u,W);
        rect((W-bar)*.5f,H-63*u,bar,41*u,base);label(help,W*.5f,H-55*u,15,ink,true);
        if(g.pause){
            rect(0,0,W,H,{4,12,23,195});
            label("长 夜 复 明",W*.5f,H*.5f-105*u,32,ink,true);
            label("日蚀井     /     模拟已暂停",W*.5f,H*.5f-43*u,18,sun,true);
            label("Esc 继续       R 重置       F11 全屏       Enter 退出",W*.5f,H*.5f+12*u,17,ink,true);
            label("I 特写    F 归正视角      F2 隐藏界面      F3 光学数据      M 声音",W*.5f,H*.5f+53*u,14,muted,true);
        }
    }
};
}
