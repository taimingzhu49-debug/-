const auto& book=g.book;
float left=.5f*(w-1280),top=.5f*(h-720);
int sel=g.record;
bool known=book.has(sel);
const char* loc[]={"日蚀井","光谱温室","日晷阵列","星环观测站","北冕站"};
const char* story[]={"井口见光","雨声渐息","长夜复明","黎明的信标","双星来信"};
const char* note[]={
    "桥锁落下时，我们第一次听见井底传来了轰鸣。",
    "水泵送出第一滴水，玻璃上的霜开始融化。",
    "第 220 天。温室的叶片朝向了太阳。",
    "那天我们只顾着看蓝环，错过了另一束光。",
    "「这里是北冕站。我们也看见了日出。」"};
const char* clue[]={
    "在主线里同时点亮日蚀井的高低双环。",
    "完成光谱温室的供水，让蓝光通过光导管。",
    "让两路光在日晷中央会合，完成主线。",
    "在番外中直接点亮蓝环，送出黎明信号。",
    "番外远靶解锁后，按 E 扫描来自夜面的回声。"};
const C shades[]={C(125,191,255),ice,gold,C(202,182,255),C(115,255,211)};
C tone=shades[sel];
if(skyReady){
    sky.setUniform("windowSize",sf::Glsl::Vec2(W,H));
    sky.setUniform("seconds",g.elapsed);
    sky.setUniform("longitude",g.planetYaw);
    sky.setUniform("selection",float(sel));
    sf::RectangleShape screen({W,H});dst.draw(screen,&sky);
}else box(0,0,w,h,C(5,15,30,244));
auto dot=[&](float x,float y,float r,C col,bool outline){
    sf::CircleShape d(r*s,48);d.setOrigin(r*s,r*s);d.setPosition(x*s,y*s);
    d.setFillColor(outline?C::Transparent:col);
    if(outline){d.setOutlineColor(col);d.setOutlineThickness(1.4f*s);}
    dst.draw(d);
};
box(left+64,top+56,41,2,tone);
label("O R B I T A L    /    A R C H I V E",left+119,top+50,14,tone,true);
label("星图档案",left+62,top+83,42,white,true,0,1.23f);
label(std::to_string(book.count())+"  /  5   已归档",left+64,top+143,15,dim);
label("Esc    返回主菜单",left+1213,top+49,16,white,false,1);
for(int i=0;i<5;i++){
    float x=left+60,y=top+173+64*i;
    bool selected=sel==i;
    box(x,y,356,55,selected?C(27,49,68,238):C(10,25,42,196));
    if(selected)box(x,y,3,55,tone);
    label("0"+std::to_string(i+1),x+20,y+19,15,selected?tone:dim,true);
    label(!book.has(i)&&i==4?"未知信号":loc[i],x+75,y+17,19,selected?white:dim,true);
    label(book.has(i)?"已记录":"待接收",x+333,y+20,14,book.has(i)?shades[i]:dim,false,1);
    V point=g.satellite(i);
    float px=left+point.x,py=top+point.y;
    dot(px,py,8,C(3,13,22,234),false);
    dot(px,py,5,book.has(i)?shades[i]:C(124,147,168),false);
    if(selected){
        dot(px,py,14+2*sinf(g.elapsed*3),tone,true);
        dot(px,py,22,C(tone.r,tone.g,tone.b,87),true);
    }
    box(px-14,py-40,28,20,C(2,11,20,203));
    label("0"+std::to_string(i+1),px,py-37,13,selected?tone:white,true,.5f);
}
box(left+60,top+526,356,53,known?tone:C(27,44,62,214));
label(known?"Enter     回到通关现场":"等待收到这段记录",left+238,top+542,18,known?C(4,15,29):dim,true,.5f);
label(known?"可切换追光，查看你留下的光路。":"主线与番外可归档，独立演示不写入。",left+61,top+595,15,dim);
label(known?story[sel]:"未接收的信号",left+531,top+525,31,white,true);
label(known?note[sel]:clue[sel],left+533,top+578,18,white);
if(known){
    auto& a=book.records[sel];
    std::string detail=sel==0?fmt("反射镜  %.2f°",a.yaw):sel==1?fmt("棱镜  %.2f°",a.prism):
        sel==2?fmt("红镜  %.2f°",a.red)+fmt("     蓝镜  %.2f°",a.blue):fmt("镜位  %.2f m",a.x)+fmt("     偏移  %+.2f m",a.z);
    label(detail,left+533,top+616,16,tone,true);
}
box(left+61,top+652,1153,1,C(84,117,148,145));
label("↑  ↓   选择记录        点击轨道节点切换        左键拖动旋转行星        J   关闭星图",left+62,top+671,15,dim);
label(g.saveError?"档案读写异常，请检查存档目录":"长夜复明   /   轨道值守日志",left+1214,top+671,15,g.saveError?gold:dim,false,1);
