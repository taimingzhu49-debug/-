// Chapter handover shows the measured output of this run.
gradient(false,0,163,197,0);gradient(false,h-245,245,0,250);
box(0,h-185,w,185,C(2,10,23,91));
label(room==1?"01     /     日蚀井":room==2?"02     /     雨谱":"03     /     回昼",41,32,16,gold,true);
label(room==1?"井口见光":room==2?"雨声渐息":"长夜复明",39,59,36,white,true,0,1.16f);
label(g.demo?"独立演示    ·    不存档":"本章完成",w-42,33,16,ice,true,1);
std::string story=room==1?"浮桥下的光导管亮了。低位环为温室供能，高位环接向远处的日晷。":
    room==2?"水滴从温室的玻璃上滑落。日晷收到了第二束光。":
    "第 220 天，夜面的温室迎来日出。值夜记录到此结束。";
label(story,w*.5f,h-158,19,white,true,.5f);
auto transfer=[&](float center,const char* from,const char* to,float value,C col){
    float x=center-194,y=h-100;
    label(from,x,y-8,16,dim,true);
    box(x+80,y,134,2,C(100,125,143));
    box(x+80,y,134*a.dawn,2,col);
    float tx=x+80+134*sat(a.dawn)*std::fmod(g.elapsed*.56f,1.f);
    box(tx-3,y-2,6,6,col);
    label(to,x+230,y-8,16,white,true);
    label(fmt("%.2f%%",value*100),x+388,y-9,17,col,true,1);
};
if(room==1){
    transfer(w*.5f-231,"低位环","温室",a.path.L,ice);
    transfer(w*.5f+231,"高位环","日晷",a.path.U,gold);
}else if(room==2)transfer(w*.5f,"蓝泵","日晷",a.path.U,ice);
else{
    transfer(w*.5f-231,"红镜","集光器",a.path.L,C(255,163,138));
    transfer(w*.5f+231,"蓝镜","集光器",a.path.U,ice);
}
label("L   追光回看       Tab   切换视角       J   星图档案",41,h-46,15,dim);
label(room==1?"Enter    进入雨谱   →":room==2?"Enter    进入回昼   →":"X    挑战余晖        Enter    返回主菜单",w-42,h-50,19,gold,true,1);
