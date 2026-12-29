#pragma once
#include "orbit_shader.hpp"
namespace arc{
struct HUD{
    sf::Font regular,bold;
    sf::RenderTexture feed,closeFeed;
    bool closeReady=false;
    bool feedReady=false;
    sf::Shader sky;
    bool skyReady=false;
    HUD(){
        skyReady=sky.loadFromMemory(orbitFragment,sf::Shader::Fragment);
        feedReady=feed.create(960,540,sf::ContextSettings(24,0,2));
        if(feedReady)feed.setSmooth(true);
        closeReady=feedReady&&closeFeed.create(600,448,sf::ContextSettings(24,0,2));
        if(closeReady)closeFeed.setSmooth(true);
        if(!regular.loadFromFile("C:/Windows/Fonts/msyh.ttc")||!bold.loadFromFile("C:/Windows/Fonts/msyhbd.ttc"))
            throw std::runtime_error("Microsoft YaHei fonts not available");
    }
    void paint(sf::RenderTarget& dst,const Play& g,GPU& gpu,float fps=0){
        if(feedReady&&g.monitoring()&&!g.w.won){
            bool detail=gpu.detailed;gpu.detailed=false;
            gpu.render(feed,g.w,g.watch(),false,g.elapsed);feed.display();
            if(closeReady&&g.closeUp()){
                gpu.render(closeFeed,g.w,g.instrument().camera(),false,g.elapsed);
                closeFeed.display();
            }
            gpu.detailed=detail;dst.setActive(true);dst.resetGLStates();
        }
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
        if(g.chart){
            #include "book_hud.inl"
            return;
        }
        if(g.title){
            gradient(true,0,w*.66f,245,0);gradient(false,h-176,176,0,193);
            float x=.072f*w,y=.5f*h-294;
            box(x,y,48,2,gold);label("E C L I P S E    /    O R B I T A L",x+66,y-5,14,gold,true);
            label(g.menu==0?"长夜复明":g.menu==1?"航行记录":g.menu==3?"独立演示":"系统设置",x,y+41,64,white,true,0,1.32f);
            label(g.menu==0?"太阳消失后的第 219 夜，轨道站收到了微光。":g.menu==3?"任选一舱，演示过程不会覆盖个人存档。":g.menu==1?"从章节入口回放，保留个人进度。":"左右键调节并试听，设置自动保存。",x,y+137,16,dim);
            const char* items[]={"继续检修","新游戏 · 苏醒","章节选择","系统设置","独立演示","退出游戏"};
            const char* chap[]={"01   日蚀井   ·   借光过桥","02   光谱温室   ·   雨谱","03   日晷阵列   ·   回昼","返回"};
            const char* opts[]={"主音量","背景音乐","脚步音量","机关与提示音","鼠标灵敏度","实时反射","通关观景","返回"};
            std::string val[]={g.mute?"静音":std::to_string(g.volume*10)+"%",std::to_string(g.music*10)+"%",std::to_string(g.stepsLevel*10)+"%",std::to_string(g.effects*10)+"%",std::to_string(g.sensitivity),g.rich?"精细":"流畅",g.cinema?"自动":"手动",""};
            int count=g.menu==0?6:g.menu==2?8:4;
            for(int i=0;i<count;i++){
                bool disabled=g.menu==0?(i==0&&!g.ready):g.menu==1&&(i<3&&i>=g.unlocked);
                bool focus=i==g.row;
                float top=y+203+(g.menu==2?42:53)*i;
                box(x,top,348,g.menu==2?37.f:45.f,focus?gold:C(6,16,28,170));
                C col=focus?C(10,21,33):disabled?C(131,148,160):white;
                std::string note=g.menu==2&&i<7?"<  "+val[i]+"  >":disabled?"未解锁":focus?"ENTER    >":"";
                if(!g.menu&&!i)note=g.ready?"0"+std::to_string(g.saved.room)+"    >":"暂无记录";
                if(!g.menu&&i==1&&g.resetAsk>0)note="再次确认覆盖进度";
                label(!g.menu?items[i]:g.menu==2?opts[i]:chap[i],x+18,top+(g.menu==2?10:13),17,col,focus);
                label(note,x+328,top+(g.menu==2?11:15),14,col,false,1);
            }
            if(!g.menu){
                box(x,y+166,216,31,C(37,27,64,239));box(x+222,y+166,126,31,C(16,53,68,238));
                label(g.book.pending?"X     继续余晖    /    番外":"X     余晖    /    凸透镜挑战",x+13,y+174,15,C(225,206,255),true);
                label("J   星图  "+std::to_string(g.book.count())+"/5",x+285,y+174,15,ice,true,.5f);
            }
            if(!g.menu)label("P   序章体验      L   追光演示      均不存档",x,y+528,15,ice);
            label("↑  ↓   选择       Enter   确认       Esc   返回       F11   全屏",x,y+557,15,dim);
            label(g.saveError?"星图读写异常":"O R B I T A L      /      01 — 03",w-x,h-42,13,dim,false,1);return;
        }
        const World& a=g.w;
        auto& net=a.net;int room=a.room;
        auto path=g.remote?a.net.rain():a.path;
        bool garden=g.garden();
        if(g.trace.open()&&!g.pause){
            #include "trace_hud.inl"
        }else if(g.review&&g.ui&&!g.pause){
            gradient(false,0,128,206,0);gradient(false,h-147,147,0,235);
            label("星图回看    /    0"+std::to_string(g.record+1),37,31,16,ice,true);
            const char* titles[]={"井口见光","雨声渐息","长夜复明","黎明的信标","双星来信"};
            label(titles[g.record],36,60,30,white,true);
            label("L   查看当时光路       F2   隐藏界面       Esc   返回星图",w*.5f,h-55,17,white,true,.5f);
        }else if(g.ui&&!g.pause&&room==4){
            #include "observatory_hud.inl"
        }else if(g.ui&&!g.pause&&a.won&&!g.debug){
            #include "dawn_hud.inl"
        }else if(g.ui&&!g.pause&&(!room||g.bench)){
            #include "bench_hud.inl"
        }else if(g.ui&&!g.pause){
            gradient(false,0,128,187,0);gradient(false,h-108,108,0,200);
            const char*objective[]={"为浮桥卷扬机供能","等待浮桥展开","在对岸扣紧桥锁","同时点亮高、低位光环","保持光路稳定","观测站已复明"};
            const char* o2[]={"用红光启动除霜闸","等待舱闸开启","穿过闸门，锁紧水阀","将蓝光导入水泵","维持水泵供能","温室已恢复循环"};
            const char* o3[]={"恢复上游蓝光","为左侧引导环供能","引导蓝光接替闸门供能","让红光也汇入中央","维持双路汇聚","长夜复明"};
            std::string zone=g.remote?"02    /    上游遥控":room==1?"01    /    日蚀井":room==2?"02    /    雨谱":"03    /    回昼";
            label(zone+(g.view.top?"    +    俯视":g.view.inspect?"    +    观测":""),36,29,15,gold,true,0,1.16f);
            label(g.remote?"调整温室输出":room==1?objective[g.phase()]:room==2?o2[g.phase()]:o3[g.phase()],36,57,23,white,true);
            auto meter=[&](float x,std::string name,float power,float need){
                C c=power>=need?ice:gold;label(name,x,33,15,white,true);
                label(fmt("%.1f%%",power*100),x+125,33,14,c,true,1);
                box(x,61,125,4,C(121,151,165,119));box(x,61,125*sat(power),4,c);box(x+125*need,58,2,10,white);
            };
            if(garden){
                meter(w-320,"红闸",path.L,.18f);meter(w-168,"蓝泵",path.U,.18f);
                label(std::string(net.filter==0?"双谱 · 减光":net.filter==1?"红光":"蓝光")+fmt("    /    棱镜 %.1f°",net.prism),w-43,90,17,white,true,1);
            }else if(room==3){
                meter(w-472,"引导",path.motor,.36f);meter(w-320,"红路",path.L,.36f);meter(w-168,"蓝路",path.U,.18f);
                label(g.chosen==1?fmt("红镜   %.1f°",net.red):fmt("蓝镜   %.1f°",net.blue),w-43,90,17,g.chosen==1?C(255,127,112):ice,true,1);
            }else if(!a.latched)meter(w-168,"卷扬机",a.path.motor,.75f);
            else{meter(w-320,"低位",a.path.L,.4f);meter(w-168,"高位",a.path.U,.4f);}
            if(g.phase()==4&&!g.remote){box(w-320,80,277*sat(a.stable/(room==1?1.2f:1.25f)),2,ice);}
            if(!g.view.inspect&&!a.won){
                auto tag=[&](V v,Part p,const char* text){
                    if(!g.view.top)return;
                    V q=g.camera().project(v,w,h);
                    if(q.z<.1f||q.x<65||q.x>w-65||q.y<140||q.y>h-112)return;
                    bool below=g.view.top&&p==Filter;
                    float top=below?q.y+22:q.y-51;
                    box(q.x-51,top,102,29,ink);box(q.x,below?q.y+6:q.y-22,1,16,gold);
                    label(text,q.x,top+7,15,g.hovering==p?gold:white,true,.5f);
                };
                if(garden){
                    tag(prismOrigin+Y*.7f,Steer,"三棱镜");tag(crank,Handle,net.pin?"已锁定":"水阀");
                }else if(room==3){
                    tag(Network::pivot(1),Steer,"红镜");tag(Network::pivot(2),SteerB,"蓝镜");
                    tag(pilot,Handle,"引导环");tag(targetSun,Handle,"集光器");
                }else{
                tag(a.rig.plate(),Filter,"分束片");tag(a.rig.mirror(),Steer,"升降镜");
                if(!a.latched)tag(lock,Handle,"机械桥锁");}
                if(g.view.top&&!g.remote){
                    V base=a.player-Y*1.46f,forward=heading(g.view.yaw);
                    V o=g.camera().project(base,w,h),d=g.camera().project(base+forward,w,h)-o;
                    float theta=atan2f(d.y,d.x);
                    sf::CircleShape ring(11*s);ring.setOrigin(11*s,11*s);ring.setPosition(o.x*s,o.y*s);
                    ring.setFillColor(ink);ring.setOutlineColor(white);ring.setOutlineThickness(1.4f*s);dst.draw(ring);
                    sf::ConvexShape arrow(3);arrow.setPoint(0,{13*s,0});arrow.setPoint(1,{-5*s,-6*s});arrow.setPoint(2,{-5*s,6*s});
                    arrow.setRotation(theta*180/pi);arrow.setPosition(o.x*s,o.y*s);arrow.setFillColor(ice);dst.draw(arrow);
                }
            }
            if(g.remote){
                box(w-320,129,278,139,ink);
                label("跨舱回传    /    03  日晷",w-302,145,15,gold,true);
                label("温室蓝泵",w-302,181,15,dim);label(fmt("%.1f%%",path.U*100),w-61,181,15,white,true,1);
                label("集光器蓝路",w-302,210,15,dim);label(fmt("%.1f%%",a.path.U*100),w-61,210,15,a.path.U>=.18f?ice:gold,true,1);
                label(a.path.U>=.18f?"接力供能":path.U==0?"未接收到上游光束":path.U<.18f?"滤轮减光，功率不足":"检查下游蓝镜和闸板",w-302,238,14,a.path.U>=.18f?ice:gold);
            }
            if(g.demo&&(!g.walking()||g.debug))label("演示模式   /   不存档",36,90,13,dim);
            if(g.debug){
                box(32,107,347,131+27.f*path.parts.size(),ink);
                label("光路追踪   /   "+std::string(g.rich?"精细":"流畅")+(fps>0?fmt("     %.0f FPS",fps):""),49,124,16,ice,true);
                label("命中物          能量         交点 ( x, y, z )",49,159,14,dim);
                const char* hit[]={"舱体","遮光架","分束片","反射镜","取光器","低位环","高位环","入射","出射","全反射","红环","蓝环","引导环","集光器","滤轮"};
                float y=190;
                for(auto& p:path.parts){
                    label(hit[p.end],49,y,15,p.band==1?C(255,112,100):p.band==2?ice:white);label(fmt("%.3f",p.energy),133,y,15,gold);
                    label(fmt("%.2f",p.b.x)+fmt("   %.2f",p.b.y)+fmt("   %.2f",p.b.z),209,y,14,white);y+=27;
                }
                label(garden?fmt("棱镜 %.1f°     n  1.46 / 1.64",net.prism):room==3?fmt("闸门开度   %.0f%%",net.shutter*100):fmt("镜面方位 %.1f°",a.rig.yaw)+fmt("      高度 %.2f m",a.rig.mirror().y),49,y+7,15,dim);
            }
            if(a.won&&a.dawn<.93f){label(room==1?"井 口 见 光":room==2?"雨 声 渐 息":"长 夜 复 明",w*.5f,h*.26f,42,white,true,.5f,1.4f);}
            #include "guide_hud.inl"
            auto tip=g.tip();
            if(!tip.empty()){box(w*.5f-260,h-108,520,40,ink);label(tip,w*.5f,h-96,16,white,false,.5f);}
            label(g.view.inspect?"I   切换镜头":g.view.top?"滚轮   缩放     右拖   环绕":"WASD   行走     右拖   环视",36,h-43,15,white);
            label(g.remote?"V   返回日晷       Q   滤轮       ← →   转棱镜       Z   撤销":garden?"Tab   视角        Q   滤轮        ← →   转棱镜        E   锁阀        Z   撤销":room==3?"Q   换镜       ← →   调镜       V   远程温室       Tab   视角       Z   撤销":"Tab   切视角       Q   分束       空格   升降       ←  →   调镜       Z   撤销",w*.5f,h-43,15,white,false,.5f);
            label("L  追光    H  提示    Esc  暂停",w-36,h-43,15,white,false,1);
        }
        }
        if(g.saveError&&!g.title)label("存档读写异常",w*.5f,24,16,gold,true,.5f);
        if(g.fade>0)box(0,0,w,h,C(2,9,16,sf::Uint8(sat(g.fade/.38f)*170)));
        if(g.pause){
            box(0,0,w,h,C(3,11,18,194));label("检修暂停",w*.5f,h*.5f-113,38,white,true,.5f,1.35f);
            label(room==4?"← →   移镜       ↑ ↓   横移       Q   换色       L   追光       H   提示":!room?"WASD   行走       E   交互       F5   角度标注       Enter   游戏中跳过序章":"T   看向目标       G   放大或收起监看       B   隐藏监看       Z   撤销",w*.5f,h*.5f-62,17,ice,false,.5f);
            label(room==4?"F   恢复俯视       Tab   步行       R   连按两次重试       退出自动存档":!room?"Tab   俯视       F   归正方向       R  连按两次重置序章":"F   面向桥梁       I   设备特写       Shift   精调       R  连按两次重置本章",w*.5f,h*.5f-26,18,dim,false,.5f);
            label("L   追光       F2   隐藏界面       F3   光路数据       F4   反射质量       F11   全屏       M   声音",w*.5f,h*.5f+22,18,dim,false,.5f);
            label("Esc   继续游戏          Enter   主菜单",w*.5f,h*.5f+102,20,gold,true,.5f);
        }
    }
};
}
