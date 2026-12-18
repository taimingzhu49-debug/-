#pragma once
namespace arc{
struct HUD{
    sf::Font regular,bold;
    HUD(){
        if(!regular.loadFromFile("C:/Windows/Fonts/msyh.ttc")||!bold.loadFromFile("C:/Windows/Fonts/msyhbd.ttc"))
            throw std::runtime_error("Microsoft YaHei fonts not available");
    }
    void paint(sf::RenderTarget& dst,const Play& g,float fps=0){
        using C=sf::Color;
        float W=float(dst.getSize().x),H=float(dst.getSize().y),s=std::min(W/1280,H/720);
        dst.setView(sf::View(sf::FloatRect(0,0,W,H)));
        float w=W/s,h=H/s;
        C white(247,248,243),gold(255,195,107),dim(184,206,218),ice(109,236,244),ink(6,15,25,215);
        auto box=[&](float x,float y,float dx,float dy,C c){
            sf::RectangleShape r({dx*s,dy*s});r.setPosition(x*s,y*s);r.setFillColor(c);dst.draw(r);
        };
        auto gradient=[&](bool horizontal,float origin,float span,int a,int b){
            sf::Vertex v[4];for(int i=0;i<4;i++){
                bool t=i==1||i==2;float p=(origin+(t?span:0))*s;
                v[i].position=horizontal?sf::Vector2f(p,i>=2?H:0):sf::Vector2f(i>=2?W:0,p);
                v[i].color=C(3,10,20,sf::Uint8(t?b:a));
            }dst.draw(v,4,sf::Quads);
        };
        auto label=[&](std::string txt,float x,float y,float size,C col,bool heavy=false,float anchor=0,float spacing=1){
            sf::Text t(sf::String::fromUtf8(txt.begin(),txt.end()),heavy?bold:regular,unsigned(std::max(10.f,roundf(size*s))));
            t.setLetterSpacing(spacing);auto r=t.getLocalBounds();
            t.setPosition(roundf(x*s-anchor*r.width-r.left),roundf(y*s-r.top));
            t.setFillColor(col);dst.draw(t);
        };
        auto fmt=[](const char*f,float val){char t[80];std::snprintf(t,sizeof t,f,val);return std::string(t);};
        if(g.title){
            gradient(true,0,w*.66f,245,0);gradient(false,h-176,176,0,193);
            float x=.079f*w,y=.30f*h;
            box(x,y-39,48,2,gold);label("ECLIPSE  /  01",x+66,y-44,14,gold,true,0,1.6f);
            label("长夜复明",x,y,74,white,true,0,1.42f);
            label("日蚀井    /    借光过桥",x,y+108,23,white,false,0,1.16f);
            label("井下只余一束光。借它铺路，再让观测站复明。",x,y+163,16,dim);
            box(x,y+242,244,53,gold);
            label(g.ready?(g.saved.stage==3?"回看日出":"继续检修"):"进入日蚀井",x+20,y+259,19,C(15,25,30),true);
            label("ENTER   >",x+221,y+263,13,C(15,25,30),true,1);
            if(g.ready)label("N    从头开始",x+270,y+261,16,white);
            label("D   独立演示         C   "+std::string(g.cinema?"通关自动观景":"通关保留视角"),x,h-91,15,white);
            label("F11   全屏        M   "+std::string(g.mute?"开启声音":"静音")+"        F4   "+(g.rich?"精细反射":"流畅模式")+"        Esc   退出",x,h-54,15,dim);
            label("OBSERVATORY      /      03",w-x,h-54,13,dim,false,1,1.35f);return;
        }
        const World& a=g.w;
        if(g.ui&&!g.pause){
            gradient(false,0,128,187,0);gradient(false,h-108,108,0,200);
            const char*objective[]={"为浮桥卷扬机供能","等待浮桥展开","在对岸扣紧桥锁","同时点亮高、低位光环","保持光路稳定","观测站已复明"};
            label(g.view.top?"01    /    俯视调度":g.view.inspect?"01    /    设备观察":"01    /    日蚀井",36,29,15,gold,true,0,1.16f);
            label(objective[g.phase()],36,57,23,white,true);
            auto meter=[&](float x,std::string name,float power,float need){
                C c=power>=need?ice:gold;label(name,x,33,15,white,true);
                label(fmt("%.1f%%",power*100),x+125,33,14,c,true,1);
                box(x,61,125,4,C(121,151,165,119));box(x,61,125*sat(power),4,c);box(x+125*need,58,2,10,white);
            };
            if(!a.latched)meter(w-168,"卷扬机",a.path.motor,.75f);
            else{meter(w-320,"低位",a.path.L,.4f);meter(w-168,"高位",a.path.U,.4f);}
            if(g.phase()==4){box(w-320,80,277*sat(a.stable/1.2f),2,ice);}
            if(!g.view.inspect&&!a.won){
                auto tag=[&](V v,Part p,const char* text){
                    if(g.hovering!=p&&!g.view.top)return;
                    V q=g.camera().project(v,w,h);
                    if(q.z<.1f||q.x<65||q.x>w-65||q.y<140||q.y>h-112)return;
                    bool below=g.view.top&&p==Filter;
                    float top=below?q.y+22:q.y-51;
                    box(q.x-51,top,102,29,ink);box(q.x,below?q.y+6:q.y-22,1,16,gold);
                    label(text,q.x,top+7,15,g.hovering==p?gold:white,true,.5f);
                };
                tag(a.rig.plate(),Filter,"分束片");tag(a.rig.mirror(),Steer,"升降镜");
                if(!a.latched)tag(lock,Handle,"机械桥锁");
                if(g.view.top){
                    V base=a.player-Y*1.46f,forward=heading(g.view.yaw);
                    V o=g.camera().project(base,w,h),d=g.camera().project(base+forward,w,h)-o;
                    float theta=atan2f(d.y,d.x);
                    sf::CircleShape ring(11*s);ring.setOrigin(11*s,11*s);ring.setPosition(o.x*s,o.y*s);
                    ring.setFillColor(ink);ring.setOutlineColor(white);ring.setOutlineThickness(1.4f*s);dst.draw(ring);
                    sf::ConvexShape arrow(3);arrow.setPoint(0,{13*s,0});arrow.setPoint(1,{-5*s,-6*s});arrow.setPoint(2,{-5*s,6*s});
                    arrow.setRotation(theta*180/pi);arrow.setPosition(o.x*s,o.y*s);arrow.setFillColor(ice);dst.draw(arrow);
                }
            }
            if(g.demo)label("演示模式   /   不存档",36,90,13,dim);
            if(g.debug){
                box(32,107,347,131+27.f*a.path.parts.size(),ink);
                label("光路追踪   /   "+std::string(g.rich?"精细":"流畅")+(fps>0?fmt("     %.0f FPS",fps):""),49,124,16,ice,true);
                label("命中物          能量         交点 ( x, y, z )",49,159,14,dim);
                const char* hit[]={"舱体","遮光架","分束片","反射镜","取光器","低位环","高位环"};
                float y=190;
                for(auto& p:a.path.parts){
                    label(hit[p.end],49,y,15,white);label(fmt("%.3f",p.energy),133,y,15,gold);
                    label(fmt("%.2f",p.b.x)+fmt("   %.2f",p.b.y)+fmt("   %.2f",p.b.z),209,y,14,white);y+=27;
                }
                label(fmt("镜面方位 %.1f°",a.rig.yaw)+fmt("      高度 %.2f m",a.rig.mirror().y),49,y+7,15,dim);
            }
            if(a.won&&a.dawn<.93f){label("长 夜 复 明",w*.5f,h*.26f,42,white,true,.5f,1.4f);}
            auto tip=g.tip();
            if(!tip.empty()){box(w*.5f-260,h-108,520,40,ink);label(tip,w*.5f,h-96,16,white,false,.5f);}
            label(g.view.inspect?"I   切换镜头":g.view.top?"滚轮   缩放     右拖   环绕":"WASD   行走     右拖   环视",36,h-43,15,white);
            label("Tab   切视角       Q   分束       空格   升降       ←  →   调镜       Z   撤销",w*.5f,h-43,15,white,false,.5f);
            label("H   提示      Esc   暂停",w-36,h-43,15,white,false,1);
        }
        if(g.fade>0)box(0,0,w,h,C(2,9,16,sf::Uint8(sat(g.fade/.38f)*170)));
        if(g.pause){
            box(0,0,w,h,C(3,11,18,194));label("检修暂停",w*.5f,h*.5f-113,38,white,true,.5f,1.35f);
            label("F   面向桥梁       I   设备特写       Shift   精调       R  连按两次重新开始",w*.5f,h*.5f-26,18,dim,false,.5f);
            label("F2   隐藏界面       F3   光路数据       F4   反射质量       F11   全屏       M   声音",w*.5f,h*.5f+22,18,dim,false,.5f);
            label("Esc   继续游戏          Enter   退出",w*.5f,h*.5f+102,20,gold,true,.5f);
        }
    }
};
}
