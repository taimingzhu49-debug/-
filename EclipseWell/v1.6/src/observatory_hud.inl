const auto& l=a.lens;
C aqua(97,255,204),violet(213,178,255),blue(102,197,255);
C beam=l.blue?blue:gold,ring=l.open?blue:gold;
gradient(false,0,163,243,0);
gradient(false,h-198,198,0,247);
label("番 外    /    余 晖    ·    星环观测站",36,25,16,violet,true);
if(a.won){
    label(l.found?"双星来信":"黎明的信标",35,56,36,white,true);
    label(l.found?"隐 藏 结 局":"观 测 完 成",w-38,32,18,l.found?aqua:gold,true,1);
    box(0,h-159,w,159,C(3,9,23,145));
    label(l.found?"光束越过夜面，第二座观测站回了一声短促的脉冲。":"五束蓝光合为一束。晨光沿着轨道传向更远的地方。",w*.5f,h-131,23,white,true,.5f);
    label(l.found?"「这里是北冕站。我们也看见了日出。」":"观测日志里，远靶的另一侧留着一条未解的记录。",w*.5f,h-84,17,l.found?aqua:violet,false,.5f);
    label("R 连按两次   重试      Tab   换视角      L   追光      J   星图      Enter   主菜单",w*.5f,h-38,16,dim,false,.5f);
}else{
    label(l.open?"远靶    /    让蓝光汇入偏心环":"近靶    /    将五束琥珀光聚在一起",36,54,23,white,true);
    label(l.found?"已收到第二座站的回信":l.open?"02    纵向调焦   +   横向偏移":"01    纵向调焦",36,94,15,l.found?aqua:dim);
    label(l.blue?"蓝光   n = 1.62":"琥珀光   n = 1.50",w-35,26,18,beam,true,1);
    label(fmt("镜位  %.2f m",l.x)+fmt("       偏移  %+.2f m",l.z),w-35,60,16,white,false,1);
    label(l.matches()?"波段匹配":"波段不符    Q 切换",w-35,92,15,l.matches()?aqua:gold,true,1);
    auto camera=g.camera();
    auto marker=[&](V p,const char* title,C color){
        V v=camera.project(p,w,h);
        if(v.z<=0||v.x<79||v.x>w-79||v.y<144||v.y>h-206)return;
        box(v.x-59,v.y-18,118,30,ink);label(title,v.x,v.y-10,15,color,true,.5f);box(v.x-1,v.y+12,2,18,color);
    };
    if(g.view.top){
        marker(l.center()+Y*2.47f,"双凸透镜",violet);
        marker({l.planeX(),l.y+2.45f,0},l.open?"偏心接收器":"校准接收器",ring);
    }
    float minZ=farT,maxZ=-farT;
    for(float value:l.spots){minZ=std::min(minZ,value);maxZ=std::max(maxZ,value);}
    float spread=maxZ-minZ;
    std::string tip;
    if(g.sweep>0)tip=g.sweep>1.03f?"正在扫描远靶背面的微弱回波……":"收到一段低频回信    /    两枚光环在刻度上对称";
    else if(g.stamp>0)tip=g.message;
    else if(g.hints==1)tip="先看五个亮点之间的距离。左右移镜，使它们靠拢。";
    else if(g.hints==2)tip=l.open?"换成蓝光后重新调焦，按 ↓ 将光斑移向刻度右侧。":"镜头靠近光源时，透镜和近靶之间的距离会增大。";
    else if(g.hints==3)tip=l.open?"暗环与蓝环在刻度上对称。它记得最初的光。":"先保持琥珀光，向左移动镜座。接近焦点时按住 Shift 微调。";
    else if(l.ghost>=3&&!l.found)tip=l.blue?"另一道环在闪烁。它似乎不接收蓝光。":"微弱的回声    /    把五个光斑都留在暗环中";
    else if(!l.matches())tip=l.open?"接收器只响应蓝光。切换波段会改变焦点。":"接收器只响应琥珀光，按 Q 切回。";
    else if(l.hits==5)tip="五束光已会聚，保持位置";
    else if(l.open&&spread<.40f)tip="按 ↑ ↓ 横移镜座，把光斑移进蓝色区域，再微调焦点。";
    else tip="按 ← → 移动镜座，观察下方五个光斑是靠拢还是散开。";
    box(0,h-166,w,166,C(3,10,23,202));
    label(tip,w*.5f,h-147,18,white,true,.5f);
    float axisY=h-84,x=w*.5f;
    auto pos=[&](float z){return x+std::clamp(z,-1.6f,1.6f)*202;};
    box(x-325,axisY,650,1,C(118,142,167));
    for(int k=-16;k<=16;k++){
        float ht=k%5?4.f:8.f;
        box(pos(.1f*k),axisY-ht,1,ht*2,dim);
    }
    auto strip=[&](float z,C col){
        float start=pos(z-l.port),end=pos(z+l.port);
        box(start,axisY-16,end-start,32,C(col.r,col.g,col.b,66));
        box(start,axisY-16,2,32,col);box(end-2,axisY-16,2,32,col);
    };
    strip(l.offset(),ring);
    if(l.open&&!l.found){
        label(g.scanned?"E   重听回波   ·   暗环已标记":"E   扫描未知回波",36,124,16,violet,true);
        if(g.sweep>0){
            float t=1.f-g.sweep/2.6f;
            float scan=x-323+646*t;
            box(scan-1,axisY-22,2,44,aqua);
            V v=camera.project({l.planeX(),l.y,-.58f},w,h);
            if(v.z>.1f){
                float r=15+std::fmod(t*3,1.f)*95;
                sf::CircleShape arc(r*s,90);arc.setPosition(v.x*s,v.y*s);arc.setOrigin(r*s,r*s);
                arc.setFillColor(C::Transparent);arc.setOutlineColor(C(121,249,254,202));arc.setOutlineThickness(s*1.5f);dst.draw(arc);
            }
        }
    }
    if(l.open&&(g.scanned||l.ghost||l.found||g.hints==3))strip(-.58f,l.found?aqua:violet);
    for(int j=0;j<5;j++){
        sf::CircleShape p(4*s,16);p.setOrigin(4*s,4*s);p.setPosition(pos(l.spots[j])*s,(axisY+(j-2)*6)*s);
        p.setFillColor(beam);p.setOutlineColor(ink);p.setOutlineThickness(s);dst.draw(p);
    }
    label("靶面光斑     "+std::to_string(l.hits)+" / 5",x-359,axisY-8,16,ring,true,1);
    label(fmt("光斑跨度   %.2f m",spread),x+359,axisY-8,16,white,true);
    box(x-323,h-59,646,3,C(48,66,89));box(x-323,h-59,646*std::max(l.hold,l.found?0.f:l.echo),3,aqua);
    label("← →   移镜      ↑ ↓   偏移      Shift   精调      Q   换色      H   提示      L   追光      Tab   换视角      F   归正      Esc   暂停",x,h-34,15,dim,false,.5f);
}
