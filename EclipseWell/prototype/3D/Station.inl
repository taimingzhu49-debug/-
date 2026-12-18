// Included from View.cpp to share the game's materials and HUD primitives.
namespace {
const sf::Color stationTint[]={{255,183,74},{73,225,255},{190,161,255}};
const char* stationName[]={u8"01   引光舱",u8"02   分束舱",u8"03   天穹舱"};
const char* opticID[]={"M1","S1","M2","M1","M2"};
const char* receiverID[]={"R1","A","B","CORE"};
}
void SceneRaster::station(const Voyage& v) {
    const float a=radians(v.overhead?v.orbit:v.yaw);
    const float e=radians(v.overhead?v.elevation:v.pitch);
    const Vec3 look{std::cos(a)*std::cos(e),std::sin(e),std::sin(a)*std::cos(e)};
    const float mid=Voyage::center(v.zone);
    eye=v.overhead ? Vec3{mid,.74f,0}+look*v.radius : v.player;
    forward=v.overhead?look*-1:look;
    right=unit(cross(forward,{0,1,0}));
    up=unit(cross(right,forward));
    zoom=rasterWidth*(v.overhead?.65f:.53f);
    const bool changed=skyStage!=5;
    drawSky(5);
    if(output) output->begin(backdrop.data(),changed);
    else {
        std::fill(depth.begin(),depth.end(),0.f);
        std::copy(backdrop.begin(),backdrop.end(),pixels.begin());
    }
    const sf::Color metal{91,122,160},pearl{197,218,234},coal{22,37,57},seam{53,78,104};
    const Vec3 Y{0,1,0};
    const auto stripe=[&](Vec3 p,Vec3 q,sf::Color c,float width) {
        const Vec3 b=unit(cross(Y,q-p))*width;
        quad({p-b,q-b,q+b,p+b},c);
    };
    // A continuous walkway along the starboard windows crosses both locks.
    for(int k=0;k<3;++k) {
        if(v.overhead && k!=v.zone) continue;
        float m=Voyage::center(k), l=m-6,h=m+6;
        auto tint=stationTint[k];
        auto power=v.powered(k)?tint:muted;
        auto route=(v.solved(k)||(k<2 && v.unlocked[k]))?green:tint;
        box({{l,-.35f,-4.6f},{h,0,4.6f}},coal);
        for(int j=0;j<8;++j) for(int b=0;b<6;++b) {
            const float x=l+j*1.5f,z=-4.5f+b*1.5f;
            quad(Quad{{{x+.014f,.002f,z+.014f},{x+1.486f,.002f,z+.014f},
                        {x+1.486f,.002f,z+1.486f},{x+.014f,.002f,z+1.486f}}},seam,true);
            line({x,.004f,z},{x+1.48f,.004f,z},{91,138,172,91});
            line({x,.004f,z},{x,.004f,z+1.48f},{91,138,172,91});
        }
        for(float z:{2.43f,3.9f}) {
            stripe({l,.009f,z},{h,.009f,z},coal,.074f);
            for(int j=0;j<8;++j) stripe({l+.08f+1.5f*j,.012f,z},{l+1.42f+1.5f*j,.012f,z},route,.018f);
        }
        if(k!=2 || v.charged()) for(int j=0;j<(k==2?4:5);++j) {
            float x=l+1.54f+2.23f*j;
            for(float s:{-1.f,1.f}) stripe({x-.21f,.014f,3.15f+s*.23f},{x+.10f,.014f,3.15f},route,.036f);
        }
        for(float s:{-1.f,1.f}) {
            if(v.overhead && (eye.z*s>3)) continue;
            float z=4.54f*s;
            box({{l,0,z-.10f},{h,.61f,z+.10f}},seam);
            box({{l,.62f,z-.15f},{h,.72f,z+.15f}},metal);
            line({l,.53f,z-s*.115f},{h,.53f,z-s*.115f},power,1);
            if(!v.overhead) {
                box({{l,3.82f,z-.15f},{h,5.04f,z+.15f}},coal);
                box({{l,3.69f,z-.17f},{h,3.84f,z+.17f}},metal);
                line({l,3.65f,z},{h,3.65f,z},power,1);
            }
            for(int j=0;j<5;++j) {
                float x=l+j*3;
                float y=v.overhead?1.41f:3.85f;
                box({{x-.107f,.7f,z-.151f},{x+.107f,y,z+.151f}},metal);
                for(float b:{.74f,y-.245f}) box({{x-.18f,b,z-.194f},{x+.18f,b+.22f,z+.194f}},coal);
                if(!v.overhead)
                    line({x,1.06f,z-s*.16f},{x,y-.35f,z-s*.16f},power,1);
            }
        }
        if(!v.overhead) {
            for(int j=0;j<4;++j) {
                float x=l+j*3;
                box({{x,4.94f,-4.6f},{x+2.99f,5.12f,4.6f}},seam);
                box({{x-.11f,4.7f,-4.6f},{x+.11f,4.96f,4.6f}},coal);
                for(float side:{-1.f,1.f}) {
                    const float z=side*2.6f;
                    box({{x+.15f,4.78f,z-.36f},{x+2.85f,4.94f,z+.36f}},coal);
                    quad(Quad{{{x+.28f,4.77f,z-.081f},{x+2.72f,4.77f,z-.081f},
                         {x+2.72f,4.77f,z+.081f},{x+.28f,4.77f,z+.081f}}},v.powered(k)?ink:muted);
                    line({x+.28f,4.773f,z+.21f},{x+2.72f,4.773f,z+.21f},power,1);
                }
            }
        }
        if(k==2) {
            const auto pad=Voyage::pad;
            const auto beacon=v.charged()?green:metal;
            lightPool(pad,beacon,1.53f);
            tube(pad+Y*.036f,Y,.066f,.94f,coal,.91f);
            tube(pad+Y*.077f,Y,.022f,.89f,beacon,.88f,.81f,true);
            drawDial(pad,1.12f,beacon,24);
            for(int n=0;n<48;++n) {
                float a=pi*n/24.f,b=pi*(n+1)/24.f;
                const Vec3 d{std::cos(a),0,std::sin(a)},e{std::cos(b),0,std::sin(b)};
                auto p=pad+Y*.092f;
                quad({p+d*.72f,p+e*.72f,p+e*.78f,p+d*.78f},beacon);
                if(v.charged()) gradient({p+d*.72f,p+e*.72f,p+e*.72f+Y*1.36f,p+d*.72f+Y*1.36f},
                    {{{50,255,198,62},{50,255,198,62},{50,255,198,0},{50,255,198,0}}},false);
            }
            auto b=Voyage::baffle;
            box(b,seam);
            for(float x:{b.min.x-.004f,b.max.x+.004f}) {
                for(float z:{-.35f,1.92f}) line({x,.13f,z},{x,3.27f,z},tint,1);
                for(int i=0;i<7;++i) {
                    float y=.37f+i*.39f;
                    box({{x-.011f,y,-.25f},{x+.011f,y+.10f,1.82f}},coal);
                }
            }
        }
        drawEmitter(v.source[k],power,false);
        if(v.powered(k)) lightPool(v.source[k],tint,1.64f);
        for(int i=Voyage::first(k);i<Voyage::first(k)+Voyage::count(k);++i) {
            auto p=v.mirrors[i].center;
            lightPool(p,i==v.selected?cyan:power,1.27f);
            drawDial(p,1.36f,i==v.selected?cyan:power,36);
            drawGimbal(v.mirrors[i],v.selected==i,false,i==1);
        }
        for(int i=0;i<4;++i) {
            const auto& r=v.rx[i];
            auto p=r.center;
            if(Voyage::sector(p.x)!=k) continue;
            const auto c=r.lit?green:tint;
            Vec3 base{p.x,0,p.z};
            lightPool(p,c,1.15f);
            tube(base+Y*.105f,Y,.21f,.41f,metal,.30f,0,true);
            tube(base+Y*.235f,Y,.05f,.285f,c,.27f);
            tube(base+Y*(p.y*.5f),Y,p.y-.44f,.138f,seam,.101f,0,true);
            tube(base+Y*(p.y-.45f),Y,.19f,.13f,metal,.20f,0,true);
            opticalFrame(r.corners(),r.normal,pearl,c);
            quad(r.corners(),coal);
            auto inset=r.corners(.297f);
            for(auto& q:inset) q=q+r.normal*.008f;
            quad(inset,r.lit?sf::Color{23,179,129}:seam);
            for(float d:{.31f,.157f}) tube(p+r.normal*.023f,r.normal,.027f,d,c,d,d-.031f,true);
            tube(p+r.normal*.021f,r.normal,.026f,.095f,r.lit?ink:c,.084f);
            if(i==3) {
                for(float radius:{.85f,1.18f,1.65f}) {
                    tube(p-r.normal*.17f,r.normal,.08f,radius,metal,radius,radius-.062f,true);
                    tube(p-r.normal*.12f,r.normal,.02f,radius-.015f,c,radius-.015f,radius-.034f);
                }
            }
        }
    }
    for(int j=0;j<=3;++j) {
        const float x=-18+12*j;
        if(v.overhead && (j<v.zone || j>v.zone+1 || (eye.x-x)*(mid-x)<0)) continue;
        const bool inner=j>0 && j<3;
        const float height=v.overhead?3.3f:5;
        const auto skin=[&](float lo,float hi) {
            box({{x-.13f,0,lo},{x+.13f,height,hi}},seam);
            for(float s:{-1.f,1.f}) {
                const float u=x+s*.14f;
                for(float z=lo+.12f;z<hi-.16f;z+=1.3f) {
                    const float end=std::min(z+1.26f,hi-.09f);
                    box({{u-.012f,.16f,z},{u+.012f,height-.14f,end}},metal);
                    const float b=u+s*.017f;
                    for(float y:{.36f,height-.45f})
                        line({b,y,z+.05f},{b,y,end-.05f},coal,1);
                    for(int i=0;i<4;++i)
                        line({b,.55f+.065f*i,z+.19f},{b,.55f+.065f*i,end-.19f},seam);
                }
            }
        };
        if(!inner) {skin(-4.6f,4.6f);continue;}
        skin(-4.6f,2.12f);
        skin(4.18f,4.6f);
        box({{x-.13f,2.79f,2.12f},{x+.13f,height,4.18f}},coal);
        const auto c=v.unlocked[j-1]?green:amber;
        for(float z:{2.03f,4.27f}) {
            box({{x-.23f,0,z-.09f},{x+.23f,2.94f,z+.09f}},coal);
            box({{x-.242f,.17f,z-.027f},{x+.242f,2.68f,z+.027f}},c);
        }
        box({{x-.245f,2.81f,2.07f},{x+.245f,3.05f,4.23f}},metal);
        box({{x-.253f,2.84f,2.19f},{x+.253f,2.93f,4.11f}},c);
        const float opening=v.door[j-1]*1.03f;
        if(opening<1.025f) for(float side:{-1.f,1.f}) {
            const float a=3.15f+side*opening,b=3.15f+side*1.03f;
            box({{x-.078f,0,std::min(a,b)},{x+.078f,2.8f,std::max(a,b)}},coal);
            box({{x-.095f,.03f,a-.02f},{x+.095f,2.78f,a+.02f}},c);
            for(float y:{.5f,2.3f}) box({{x-.084f,y,std::min(a,b)},{x+.084f,y+.14f,std::max(a,b)}},seam);
        }
    }
    auto visible=[&](const Segment& s) {return !v.overhead || s.channel==v.zone;};
    if(v.hints && !v.done) {
        Voyage guide=v;
        for(int i=0;i<5;++i) guide.mirrors[i]=guide.aim(i);
        guide.update(0);
        for(auto& s:guide.rays) if(s.channel==v.zone) {
            auto d=s.end-s.start;
            const float len=std::sqrt(dot(d,d));
            for(float b=0;b<len;b+=.34f)
                line(s.start+d*(b/len),s.start+d*std::min(1.f,(b+.18f)/len),{128,255,175,183},1);
        }
    }
    std::vector<Segment> rays;
    for(auto& s:v.rays) if(visible(s)) rays.push_back(s);
    drawBeam(rays);
    for(auto& s:rays) {
        flare(s.start,bandColor(s.band),9);
        flare(s.end,s.endSurface==Surface::Receiver?green:bandColor(s.band),s.endSurface==Surface::Receiver?22:11);
    }
}

int View::pickVoyage(const Voyage& v,sf::Vector2f mouse) const {
    int pick=-1;
    float best=1;
    for(int i=Voyage::first(v.zone);i<Voyage::first(v.zone)+Voyage::count(v.zone);++i) {
        const auto p=project(v.mirrors[i].center);
        if(!p.inverseDepth) continue;
        const float r=std::max(36.f,zoom*windowWidth/rasterWidth*p.inverseDepth*1.13f);
        const float x=mouse.x-p.x*windowWidth/rasterWidth,y=mouse.y-p.y*windowHeight/rasterHeight;
        float d=(x*x+y*y)/(r*r);
        if(d<best) {pick=i;best=d;}
    }
    return pick;
}
void View::drawVoyage(sf::RenderTarget& target,const Voyage& v,sf::Vector2i mouse,float dt) {
    pointer=mouse;
    auto oldSize=canvas;
    fitCanvas(target,true);
    const auto& prev=previousStation;
    bool dirty=!stationCached || canvas!=oldSize || v.zone!=prev.zone || v.selected!=prev.selected ||
        v.overhead!=prev.overhead || v.player.x!=prev.player.x || v.player.z!=prev.player.z ||
        v.yaw!=prev.yaw || v.pitch!=prev.pitch || v.radius!=prev.radius || v.orbit!=prev.orbit ||
        v.elevation!=prev.elevation || v.hints!=prev.hints || v.door!=prev.door || v.charged()!=prev.charged();
    for(int i=0;i<5;++i) dirty=dirty || v.mirrors[i].yaw!=prev.mirrors[i].yaw ||
        v.mirrors[i].pitch!=prev.mirrors[i].pitch;
    lastSelection=-1;
    if(dirty) {
        station(v);
        if(output) output->finish(); else texture.update(pixels.data());
        previousStation=v;
        stationCached=true;
    }
    const auto& display=output?output->image():texture;
    target.clear(night);
    sf::Sprite scene(display);
    scene.setScale(float(windowWidth)/rasterWidth,float(windowHeight)/rasterHeight);
    target.draw(scene);
    beamTravel=std::fmod(beamTravel+dt*3.7f,3.2f);
    if(v.overhead) {
        std::vector<Segment> local;
        for(auto& s:v.rays) if(s.channel==v.zone) local.push_back(s);
        drawPulses(target,local,true);
    } else drawPulses(target,v.rays,true);
    const auto k=v.zone;
    const auto tint=stationTint[k];
    const sf::Color glass{5,16,31,235};
    std::vector<sf::FloatRect> labels;
    auto tag=[&](Vec3 pos,const char* name,sf::Color c) {
        auto p=project(pos);
        if(!p.inverseDepth) return;
        float x=p.x*windowWidth/rasterWidth,y=p.y*windowHeight/rasterHeight;
        if(x<46 || x>1154 || y<100 || y>604) return;
        sf::FloatRect r{x-30,y-13,60,26};
        for(auto& l:labels) if(l.intersects(r)) r.left=l.left+68;
        labels.push_back(r);
        rounded(target,r,6,glass,c);
        centeredText(target,name,r,14,c,true);
    };
    for(int i=Voyage::first(k);i<Voyage::first(k)+Voyage::count(k);++i)
        tag(v.mirrors[i].center+Vec3{0,.98f,0},opticID[i],i==v.selected?cyan:ink);
    for(int i=0;i<4;++i) if(Voyage::sector(v.rx[i].center.x)==k)
        tag(v.rx[i].center+Vec3{0,.84f,0},receiverID[i],v.rx[i].lit?green:tint);
    if(k==2 && v.charged() && !v.onPad()) tag(Voyage::pad+Vec3{0,1.13f,0},u8"发射台",green);
    if(k<2) tag({Voyage::center(k)+5.7f,2.44f,3.15f},v.unlocked[k]?u8"通行":u8"锁定",v.unlocked[k]?green:amber);
    if(v.overhead && v.location()==k) {
        auto p=project(v.player-Vec3{0,1.32f,0});
        if(p.inverseDepth) {
            float x=p.x*windowWidth/rasterWidth,y=p.y*windowHeight/rasterHeight;
            dotMark(target,x,y,10,night); dotMark(target,x,y,6,green);
            text(target,u8"你",x+12,y-9,14,green);
        }
    }
    panel(target,0,0,1200,76,glass);
    panel(target,0,75,1200,1,border);
    button(target,homeVoyage,u8"‹  主菜单");
    text(target,u8"跨舱接力",150,16,19,ink,true);
    text(target,clockText(int(v.elapsed))+"    /    "+(v.overhead?u8"俯视":u8"步行"),151,43,13,muted);
    for(int j=0;j<3;++j) {
        const auto r=roomTab(j);
        button(target,r,stationName[j],false,j==k);
        dotMark(target,r.left+17,r.top+19,4,v.solved(j)?green:v.reached(j)?stationTint[j]:muted);
        panel(target,r.left+6,61,156,2,border);
        float charge=j<2?v.charge[j]:std::min(1.f,v.stable/.85f);
        panel(target,r.left+6,61,156*charge,2,green);
    }
    button(target,modeSwitch,v.overhead?u8"步行   Tab":u8"俯视   Tab",false,v.overhead);
    button(target,voyageHelp,v.hints?u8"隐藏   H":u8"提示   H",false,v.hints);

    // Live deck plan. The arrow shows the player's true heading, even in remote view.
    rounded(target,{939,90,239,94},8,glass,border);
    auto map=[](Vec3 p) {return sf::Vector2f{1058+p.x*5.89f,137+p.z*6.35f};};
    for(int j=0;j<3;++j) {
        const float left=952+j*70.67f;
        panel(target,left,107,69,60,j==k?sf::Color{33,61,84}:card);
        if(j<2) panel(target,left+69,150,2,14,v.unlocked[j]?green:amber);
    }
    for(const auto& s:v.rays) {
        const sf::Vertex line[]={{map(s.start),bandColor(s.band)},{map(s.end),bandColor(s.band)}};
        target.draw(line,2,sf::Lines);
    }
    for(const auto& m:v.mirrors) {
        auto p=map(m.center); dotMark(target,p.x,p.y,2.3f,ink);
    }
    for(auto& r:v.rx) {
        auto p=map(r.center);
        dotMark(target,p.x,p.y,3,r.lit?green:amber);
    }
    auto dst=map(Voyage::pad);
    dotMark(target,dst.x,dst.y,4,v.charged()?green:muted);
    dotMark(target,dst.x,dst.y,2,night);
    auto pt=map(v.player);
    sf::ConvexShape arrow(3);
    arrow.setPoint(0,{8,0}); arrow.setPoint(1,{-5,-5}); arrow.setPoint(2,{-5,5});
    arrow.setRotation(v.yaw); arrow.setPosition(pt); arrow.setFillColor(green); target.draw(arrow);
    const auto& m=v.mirrors[v.selected];
    std::string goal=k==0?u8"将金光反射到 R1":k==1?u8"让 A 和 B 同时受光":u8"绕过隔板，点亮主塔";
    std::string step=k==0?u8"调节 M1 的水平角和俯仰角。":k==1?u8"S1 反射到 A，透射光经 M2 到 B。":u8"先让 M1 照到 M2，再转向 CORE。";
    if(!v.powered(k)) {
        goal=u8"上游光路中断";
        step=u8"点击上方未亮绿灯的前舱，修复光路。";
    } else if(v.solved(k)) {
        goal=k==2?u8"核心充能中":!v.unlocked[k]?u8"保持光路稳定":u8"舱门已开启";
        step=k==2?u8"保持两级中继供电。":v.overhead?u8"按 Tab 回到步行，沿箭头进入下一舱。":u8"沿绿色箭头穿过舱门，前往下一舱。";
    }
    if(k==2 && v.charged()) {
        goal=v.done?u8"信号已发送":v.transmit>0?u8"信号发送中":u8"前往绿色发射台";
        step=v.overhead?u8"按 Tab 回到步行，沿箭头前往发射台。":u8"在主塔旁的绿色圆台上站稳即可发射。";
    }
    if(v.transmit>0 && !v.done) {
        panel(target,480,422,240,5,night);
        panel(target,480,422,240*std::min(1.f,v.transmit/.65f),5,green);
    }
    rounded(target,{22,518,392,105},9,glass,border);
    panel(target,22,532,3,76,v.solved(k)?green:tint);
    text(target,goal,43,533,21,v.solved(k)?green:ink,true);
    text(target,step,43,572,16,ink);
    text(target,k==1?std::string("A  ")+(v.rx[1].lit?"ON":"OFF")+"       B  "+(v.rx[2].lit?"ON":"OFF"):
        (v.powered(k)?u8"输入光源在线":u8"输入光源离线"),43,598,13,v.powered(k)?cyan:muted);

    rounded(target,{861,474,326,158},8,glass,border);
    text(target,std::string(opticID[v.selected])+"    "+u8"水平 "+angleString(m.yaw)+"    "+u8"俯仰 "+angleString(m.pitch),877,489,16,ink);
    for(int i=0;i<Voyage::count(k);++i) {
        const int id=Voyage::first(k)+i;
        button(target,opticTab(i),std::to_string(i+1)+"    "+opticID[id],false,v.selected==id);
    }
    button(target,restartZone,u8"本舱复位   R");
    if(v.hints) {
        const auto aim=v.aim(v.selected);
        const float dx=std::remainder(aim.yaw-m.yaw,360.f),dy=aim.pitch-m.pitch;
        rounded(target,{20,90,420,76},7,glass,border);
        text(target,u8"绿色虚线为参考光路",37,101,16,green,true);
        text(target,std::string(opticID[v.selected])+u8"   水平调整 "+angleString(dx)+u8"    俯仰调整 "+angleString(dy),37,132,16,ink);
        button(target,autoAim,u8"校准当前镜   G",true);
    } else button(target,autoAim,u8"查看光路   H");
    panel(target,0,642,1200,38,night);
    centeredText(target,v.overhead?u8"左键拖动调镜     方向键微调     右键旋转     滚轮缩放     点击已到达舱室远程调整     Tab 返回步行     F11 全屏":
        u8"WASD 移动     F 朝向舱尾     右键拖动转头     左键拖动调镜     方向键微调     1 / 2 选镜     Tab 俯视     H 提示     F11 全屏",
        {0,642,1200,38},15,ink);
    if(v.done) {
        panel(target,0,76,1200,566,{1,8,17,133});
        rounded(target,{337,185,526,313},13,{8,23,40,249},border);
        centeredText(target,"O B S E R V A T O R Y     /     0 3", {340,211,520,29},14,green);
        centeredText(target,u8"长夜复明",{340,250,520,61},38,ink,true);
        centeredText(target,u8"三舱光路已贯通，主塔重新向星空发出信号。",{340,321,520,32},17,ink);
        centeredText(target,clockText(v.elapsed)+std::string(v.assisted?u8"    /    辅助校准":u8"    /    自主校准"),{340,358,520,31},16,amber);
        button(target,againVoyage,u8"重新挑战    R",true);
    }
}
