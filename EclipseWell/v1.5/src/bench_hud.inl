// 3-D guides use the actual pair of segments on either side of the chosen surface.
const Camera cam=g.camera();
gradient(false,0,139,226,0);gradient(false,h-139,139,0,230);
label(!room?"00    /    苏醒     ·     轨道校准舱":room==1?"01    /    日蚀井":room==2?"02    /    雨谱":"03    /    回昼",35,27,16,ice,true);
const bool active=g.bench;
auto tag=[&](V p,std::string text,C cl,float width){
    V v=cam.project(p,w,h);
    if(v.z<=.1f||v.x<width*.5f||v.x>w-width*.5f||v.y<108||v.y>h-131)return;
    box(v.x-width*.5f,v.y-17,width,32,ink);
    label(text,v.x,v.y-9,15,cl,true,.5f);
    box(v.x-1,v.y+15,2,13,cl);
};
std::string action;
if(!room){
    bool power=a.lever>0,hit=a.path.U>=.75f;
    label(!power?"唤醒控制台":a.latched?"穿过舱门，进入日蚀井":active?"将光束引向金色接收环":"靠近反射镜",35,56,25,white,true);
    if(!active){
        label("Enter   跳过序章",w-36,31,16,dim,false,1);
        V target=g.waypoint();
        float d=horizontal(a.player,target);
        tag(target+Y*(!power?.77f:1.22f),std::string(!power?"电源":a.latched?"出口":"反射镜")+fmt("   %.1f m",d),gold,145);
        V screen=cam.project(target,w,h);
        bool away=screen.z<=0||screen.x<50||screen.x>w-50;
        if(g.view.top)action="Tab   返回步行视角，靠近设备操作";
        else if(a.latched)action=a.bridge<1?"光路已锁定，舱门正在开启":"沿青色箭头穿过舱门";
        else if(g.nearby())action=power?"E   进入光学校准台":"E   接通电源";
        else action=away?(screen.x<w*.5f?"目标在左侧    /    按住右键转身":"目标在右侧    /    按住右键转身"):"W A S D   移动到标记附近";
    }else{
        if(g.blend>.95f)tag(wakeGoal+Y*.88f,hit?"已接收   95%":"接收环",hit?ice:gold,126);
        action=a.latched?"光路已锁定，舱门正在开启":hit?"保持光路稳定":"按住左右方向键或左右拖动，观察光斑移动";
        box(w*.5f-134,h-115,268,4,ink);
        box(w*.5f-134,h-115,268*sat(a.stable/.85f),4,ice);
    }
}else{
    float angle=room==1?a.rig.yaw:room==2?net.prism:g.chosen==1?net.red:net.blue;
    std::string device=room==1?(a.raised?"升降镜 · 高位":"升降镜 · 低位"):room==2?(net.filter==0?"棱镜 · 双谱":net.filter==1?"棱镜 · 红光":"棱镜 · 蓝光"):g.chosen==1?"日晷 · 红镜":"日晷 · 蓝镜";
    label(device+fmt("    %.1f°",angle),35,56,23,white,true);
    action=room==1?(a.withdrawn?"Q   插回分束片":"Q   移开分束片"):room==2?"Q   切换滤轮":"Q   切换镜面";
    if(room==1)action+="      空格   切换高度";
    action+="      ←  →   旋转      Shift   精调";
}
if(active&&g.angles&&g.blend>.94f){
    const auto& seg=a.path.parts;
    bool found=false;
    for(size_t j=0;j+1<seg.size();++j){
        auto& in=seg[j];auto& out=seg[j+1];
        bool glassIn=in.end==Entry;
        if(in.end!=Mirror&&!glassIn)continue;
        if(room==3&&in.band!=g.chosen)continue;
        if(len(out.a-in.b)>.01f||in.band!=out.band)continue;
        V p=in.b,v=unit(in.a-p),q=unit(out.b-p),n=unit(in.n);
        if(dot(v,n)<0)n=-n;
        V other=glassIn?-n:n;
        auto angle=[](V x,V y){return acosf(std::clamp(dot(x,y),-1.f,1.f))*180.f/pi;};
        auto line=[&](V a0,V b0,C color){
            V a1=cam.project(a0,w,h),b1=cam.project(b0,w,h);
            if(a1.z<=0||b1.z<=0)return;
            V perp=unit(V{a1.y-b1.y,b1.x-a1.x,0});
            auto strip=[&](float radius,C c0){
                V offset=perp*radius;
                auto vertex=[&](V x){return sf::Vertex({s*x.x,s*x.y},c0);};
                sf::Vertex l[4]={vertex(a1-offset),vertex(a1+offset),vertex(b1+offset),vertex(b1-offset)};
                dst.draw(l,4,sf::Quads);
            };
            strip(1.66f,C(4,15,21,170));strip(.92f,color);
        };
        for(int k=-6;k<15;k++)line(p+n*(k*.14f),p+n*(k*.14f+.084f),ice);
        for(int k=0;k<28;k++){
            auto arc=[&](V a0,V b0,int step){return p+unit(mix(a0,b0,float(step)/28))*1.22f;};
            line(arc(n,v,k),arc(n,v,k+1),white);
            line(arc(other,q,k),arc(other,q,k+1),gold);
        }
        if(!room)tag(p+n*2.55f,"法线",ice,60);
        box(w-295,24,260,100,ink);
        label(glassIn?(in.band==1?"折射   /   红光":"折射   /   蓝光"):"反射   /   镜面",w-275,39,15,ice,true);
        label("入射角",w-275,72,15,white);label(fmt("%.1f°",angle(v,n)),w-215,70,19,white,true);
        label(glassIn?"折射角":"反射角",w-152,72,15,gold);label(fmt("%.1f°",angle(q,other)),w-93,70,19,gold,true);
        found=true;break;
    }
    if(!found)label("当前无光束到达所选表面",w-36,31,16,dim,false,1);
}
if(g.stamp>0)action=g.message;
label(action,w*.5f,h-90,20,white,true,.5f);
label(active?"E   离开校准台      L   追光      F5   角度标注      Tab   俯视切换":"按住右键   环顾      F   面向舱门      Tab   切换视角      Esc   暂停",w*.5f,h-44,15,dim,false,.5f);
