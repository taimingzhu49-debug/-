const Trace& tr=g.trace;
const auto& ray=tr.current();
const int band=tr.route().band;
const C beam=band==1?C(255,140,115):band==2?ice:gold;
const int n=tr.count(),j=tr.cursor;
float fraction=tr.amount();
auto name=[&](int i){return Trace::name(tr.at(i).end,tr.room);};
const Camera camera=g.camera();
gradient(false,0,160,248,0);gradient(false,h-180,180,0,248);
auto dotAt=[&](float x,float y,float r,C color,bool hollow=false){
    sf::CircleShape circle(r*s,40);
    circle.setOrigin(r*s,r*s);circle.setPosition(x*s,y*s);
    circle.setFillColor(hollow?C::Transparent:color);
    if(hollow){circle.setOutlineColor(color);circle.setOutlineThickness(s*1.6f);}
    dst.draw(circle);
};
V head=camera.project(mix(ray.a,ray.b,fraction),w,h);
dotAt(head.x,head.y,14+2*sinf(tr.age*5),beam,true);
dotAt(head.x,head.y,4,white);
float px=std::clamp(head.x,90.f,w-90);
float py=head.y>h*.45f?head.y-54:head.y+54;
box(px-70,py-16,140,31,ink);
label(std::string(fraction<1?"前往  ":"到达  ")+name(j),px,py-8,15,beam,true,.5f);
box(px-1,py>head.y?py-34:py+15,2,18,beam);
std::string branch=tr.room==4?"光束  "+std::to_string(tr.selected+1)+" / 5":band==1?"红光":band==2?"蓝光":tr.room==1&&tr.routes.size()>1?(tr.at(n-1).end==Winch||tr.at(n-1).end==Low?"直行支路":"反射支路"):"主光路";
label("追  光     /     "+branch+"     ·     "+std::to_string(j+1)+" / "+std::to_string(n),38,28,17,beam,true);
label(std::string(j?name(j-1):tr.room==3?"光导出口":"光源")+"    →    "+name(j),38,58,26,white,true);
label("本段光量",w-277,30,15,dim);label("本段长度",w-141,30,15,dim);
label(fmt("%.2f%%",ray.energy*100),w-277,57,24,beam,true);
label(fmt("%.2f m",len(ray.b-ray.a)),w-141,57,24,white,true);
float cy=h-84;
box(0,h-151,w,151,C(4,13,25,205));
label(tr.why(),w*.5f,h-134,19,white,true,.5f);
const float x0=96,span=w-192,dx=span/n;
box(x0,cy-1,span,2,C(70,89,108));box(x0,cy-1,dx*(j+fraction),2,beam);
for(int i=0;i<=n;i++){
    float x=x0+dx*i;
    bool reached=i<=j+fraction;
    dotAt(x,cy,5,reached?beam:C(98,119,135));
    if(i==j+1)dotAt(x,cy,9,beam,true);
    label(i?name(i-1):tr.room==3?"光导出口":"光源",x,cy+13,14,i==j+1?beam:dim,i==j+1,.5f);
}
label(tr.playing?"空格   暂停":tr.done()?"空格   重播":"空格   继续",39,h-31,15,white,true);
label(tr.routes.size()>1?"←  →   逐段查看      Q   切换支路      点击节点跳转":"←  →   逐段查看      点击节点跳转",w*.5f,h-31,15,dim,false,.5f);
label("L   返回游戏",w-38,h-31,15,ice,true,1);
