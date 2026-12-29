auto r=g.closeRect(w,h);auto port=g.instrument();
float u=r.left,v=r.top;
C color=port.band==1?C(255,125,112):port.band==2?ice:gold;
bool dual=room==3&&len(port.pos-targetSun)<.01f;
bool live=dual?path.L>=.36f&&path.U>=.18f:port.power>=port.need;
C status=live?C(115,255,191):gold;
box(u-2,v-2,304,r.height+4,C(5,17,29,252));
box(u,v,300,34,C(12,32,48));
box(u+14,v+13,7,7,color);
label(dual?"中央集光器":port.name,u+31,v+9,15,white,true);
label("接收端    /    实时",u+284,v+10,13,dim,false,1);
if(closeReady){
    sf::Sprite view(closeFeed.getTexture());view.setPosition(u*s,(v+34)*s);
    view.setScale(.5f*s,.5f*s);dst.draw(view);
}else label("近景不可用",u+150,v+139,15,dim,true,.5f);
for(float x:{u+11,u+289})for(float y:{v+46,v+246}){
    box(x,y,x>u+150?-12.f:12.f,1,dim);
    box(x,y,1,y>v+140?-12.f:12.f,dim);
}
box(u,v+258,300,1,C(50,90,112));
if(dual){
    auto channel=[&](float top,const char* name,float value,float threshold,C tint){
        label(name,u+18,top,15,tint,true);
        label(fmt("%.1f%%",value*100),u+78,top-2,19,white,true);
        label(fmt("门槛  %.0f%%",threshold*100),u+282,top+1,15,dim,false,1);
        box(u+18,top+28,264,5,C(45,66,81));
        box(u+18,top+28,264*sat(value),5,tint);
        box(u+18+264*threshold,top+24,2,13,white);
    };
    channel(v+275,"红路",path.L,.36f,C(255,132,116));
    channel(v+325,"蓝路",path.U,.18f,ice);
}else{
label("实收光量",u+17,v+278,14,dim);
label(fmt("%.1f%%",port.power*100),u+16,v+303,32,white,true);
label(fmt("门槛  %.0f%%",port.need*100),u+282,v+317,16,dim,false,1);
box(u+18,v+353,264,6,C(45,66,81));
box(u+18,v+353,264*sat(port.power),6,live?status:color);
box(u+18+264*port.need,v+348,2,16,white);
}
label(live?"供能达标":"等待供能",u+18,v+383,14,status,true);
label(port.reason,u+18,v+409,17,white,true);
