#pragma once
#include "hall.hpp"
namespace arc{
const Material copper{0xdc6633,.74f,.29f},pine{0x114449,.33f,.33f},mint=light(0x6cffe1,1.15f),rose=light(0xff303f,1.26f),blueLit=light(0x248aff,1.46f);
inline Material dye(int band){return band==1?rose:band==2?blueLit:whiteHot;}
inline void pedestal(Mesh&m,V p,float r){
    V b=p-Y*p.y;
    for(float h:{.08f,.19f,.24f})m.cyl(b+Y*h,Y,r*(1.f-h),.1f,h==.19f?bronze:black,48,.018f);
    m.cyl(b+Y*(p.y*.5f),Y,r*.23f,p.y,iron,32,.03f);
    for(int j=0;j<6;j++){
        V u=heading(j*60.f);
        m.pipe(b+u*(r*.6f)+Y*.2f,b+u*(r*.23f)+Y*(p.y*.68f),.042f,bronze);
        m.bolt(b+u*(r*.75f)+Y*.23f,Y,.045f);
    }
    m.cyl(p-Y*.08f,Y,r*.74f,.15f,enamel,48,.03f);
    m.ring(p,Y,r*.61f,r*.68f,.032f,gold);
    m.ring(b+Y*.008f,Y,r*1.15f,r*1.15f+.018f,.009f,bronze);
}
inline void inlet(Mesh&m,V p,V d,int b){
    for(int i=0;i<7;i++)m.cyl(p-d*(.12f*i+.065f),d,i%2?.47f:.54f,.119f,i%2?iron:enamel,48,.015f);
    m.cyl(p,d,.41f,.04f,black);m.cyl(p+d*.024f,d,.215f,.029f,dye(b));
    m.ring(p+d*.03f,d,.31f,.349f,.051f,dye(b));
    m.ring(p+d*.052f,d,.391f,.488f,.099f,bronze);
    for(int i=0;i<12;i++)m.bolt(p+d*.105f+(Y*cosf(i*pi/6)+cross(Y,d)*sinf(i*pi/6))*.44f,d,.023f);
}
inline void foliage(Mesh&m,V root,int seed,float size){
    for(int k=0;k<19;k++){
        V u=heading(seed+k*137.53f),v=cross(u,Y);float h=size*(.64f+.35f*sinf(k*12.72f+seed));
        auto tip=[&](float t){return root+Y*(h*(2.8f*t-1.58f*t*t))+u*(size*(.11f+.36f*(1-h/size))*t*t);};
        for(int j=0;j<6;j++){
            float a=j/6.f,b=(j+1)/6.f;V p=tip(a),q=tip(b);
            auto edge=[&](float t){return (v*(.067f*size)-Y*(.014f*size))*sinf(t*pi);};
            m.quad(p,q,q+edge(b),p+edge(a),Material(k%2?0x278360:0x55b573,.13f,.36f));
            m.quad(p,q,q-edge(b),p-edge(a),Material(k%3?0x167970:0x91c64b,.08f,.41f));
        }
    }
}
inline void foundation(Mesh&m,int room){
    bool rain=room==2;
    for(int i=0;i<13;i++)for(int j=-5;j<5;j++)
        m.box({-9.75f+i*1.5f,-.101f,.7f+j*1.4f},{1.489f,.2f,1.388f},rain?Material(0x244448,.28f,.23f,2):Material(0x322b46,.46f,.3f,2));
    m.box({-1,-.27f,0},{19.4f,.2f,14},black);
    for(float s:{-1.f,1.f}){
        m.box({-1,.18f,s*6.83f},{19,.35f,.34f},iron);
        m.box({-1,.343f,s*6.63f},{19,.042f,.046f},rain?mint:amber);
        for(int j=0;j<7;j++){
            V p{-9.25f+j*2.7f,0,6.23f*s};
            if(rain){
                m.box(p+Y*.27f,{2.56f,.54f,1.07f},pine);
                m.box(p+Y*.54f,{2.63f,.096f,1.13f},chrome);
                m.box(p+Y*.41f-Z*(s*.55f),{2.35f,.035f,.038f},mint);
                for(int k=-2;k<=2;k++)foliage(m,p+Y*.576f+X*(k*.45f),213*j+k,1.1f+.76f*fabsf(sinf(j*2.5f+k)));
            }else{
                m.cyl(p+Y*.17f,Y,.39f,.34f,iron,12,.025f);
                m.ring(p+Y*.347f,Y,.245f,.333f,.074f,amber,12);
            }
        }
    }
    if(rain){
        for(float s:{-1.f,1.f})m.box({-.8f,.007f,-4.45f+.82f*s},{17.75f,.012f,.032f},mint);
        for(int k=0;k<14;k++){
            V q{-9.5f+k*1.21f,.009f,-4.45f};
            for(float s:{-1.f,1.f})m.block(q+Z*(s*.13f),X*.025f,Y*.003f,{- .1f,0,.13f*s},bronze);
        }
        inlet(m,lamp2,X,0);pedestal(m,lamp2-X*.34f-Y*.47f,.61f);
        pedestal(m,prismOrigin-Y*.98f,1.51f);
        pedestal(m,{-6.5f,1.36f,-2.3f},.43f);
        for(auto p:{redPort,bluePort}){
            receiverStand(m,p,-X);m.ring(p,-X,.665f,.714f,.13f,p.z<3?rose:blueLit);
        }
        for(float z:{-5.44f,-3.46f}){
            m.box({1.2f,1.8f,z},{.42f,3.6f,.21f},enamel);
            m.box({.96f,1.8f,z},{.086f,3.6f,.078f},bronze);
        }
        m.box({1.2f,3.47f,-4.45f},{.44f,.32f,2.27f},pine);
        for(float z:{-5.67f,1.48f}){
            float l=z<0?.59f:9.78f;
            m.box({1.2f,.41f,z},{.24f,.82f,l},pine);
            m.box({1.2f,.86f,z},{.29f,.078f,l},gold);
            m.box({1.05f,.78f,z},{.028f,.036f,l},mint);
        }
        pedestal(m,crank,.385f);
    }else{
        for(int b:{1,2}){
            V p=Network::pivot(b),d=Network::incident(b);
            inlet(m,p-d*2.63f,d,b);pedestal(m,p-d*2.93f-Y*.49f,.57f);
            pedestal(m,p-Y*.85f,.92f);
            for(int i=0;i<48;i++){
                V u=heading(i*7.5f);m.block(p-Y*1.99f+u*1.29f,u*(i%4?.052f:.113f),Y*.004f,cross(u,Y)*.015f,i%4?bronze:dye(b));
            }
        }
        for(float r:{1.6f,3.7f,3.79f,5.4f,5.67f})m.ring({-1,.009f,0},Y,r,r+.032f,.013f,bronze,128);
        for(int j=0;j<96;j++){
            V u=heading(j*3.75f);m.block(V{-1,.014f,0}+u*5.53f,u*(j%4?.045f:.117f),Y*.006f,cross(u,Y)*.023f,j%4?gold:amber);
        }
        receiverStand(m,pilot,-X);receiverStand(m,targetSun,-X);
        m.ring(pilot,-X,.667f,.735f,.112f,rose);
        for(float z:{.16f,6.36f}){
            m.cyl({.18f,1.54f,z},Y,.08f,3.08f,bronze);
            for(int j=0;j<3;j++)m.cyl({.18f,j+.2f,z},Y,.115f,.159f,chrome);
        }
    }
}
inline void skyline(Mesh&m,int room,bool top){
    bool rain=room==2;
    for(float s:{-1.f,1.f}){
        m.box({-1,.51f,s*6.94f},{19.23f,1.02f,.116f},rain?pine:navy);
        m.box({s>0?8.49f:-10.46f,.55f,0},{.11f,1.1f,14},iron);
        for(int i=0;i<8;i++){
            V p{-10.33f+i*2.67f,0,6.9f*s};
            float h=top?1.15f:rain?8.42f:4.27f;
            m.box(p+Y*(h/2),{.13f,h,.16f},rain?chrome:bronze);
            if(!top)m.box(p+Y*(h/2)-Z*(.109f*s),{.041f,h,.032f},rain?mint:amber);
        }
    }
    if(top)return;
    if(rain){
        for(int j=0;j<8;j++){
            float x=-10.33f+j*2.67f;
            for(float s:{-1.f,1.f}){
                V a{x,7.92f,6.9f*s},b{x,10.16f,0};
                m.pipe(a,b,.173f,enamel);m.pipe(a-Y*.185f,b-Y*.185f,.035f,mint);
                m.pipe(a-Y*2.96f,a-Z*(s*3.78f)+Y*1.2f,.086f,bronze);
                V q{x,6.93f,s*4.61f};m.pipe(q,q+Y*1.97f,.021f,bronze);
                m.cyl(q,Y,.36f,.17f,iron);m.cyl(q-Y*.111f,Y,.305f,.06f,mint);
                for(int k=0;k<4;k++){
                    V t{x+.29f+.54f*k,8.23f,s*6.52f};
                    m.cable(t,t-Y*(1.94f+sinf(float(j+k))),t+X*.72f-Y*2,t+X*.73f,.028f,pine);
                    m.pipe(t,t-Y*1.33f,.012f,gold);m.cyl(t-Y*1.35f,Y,.183f,.14f,bronze,12);foliage(m,t-Y*1.33f,88*j+k,.66f);
                }
            }
        }
        for(float z:{-6.f,-3.f,0.f,3.f,6.f})m.pipe({-10.38f,10.04f-fabsf(z)*.322f,z},{8.44f,10.04f-fabsf(z)*.322f,z},.093f,iron);
        for(int i=-4;i<=4;i++){
            V p{8.34f,0,i*1.55f};m.pipe(p,p+Y*8.06f,.091f,chrome);
            for(int j=0;j<3;j++){
                V b=p+Y*(.98f+j*2.24f);
                m.cyl(b,Y,.65f,.24f,pine,24,.04f);m.ring(b+Y*.09f,Y,.644f,.668f,.041f,mint);
                foliage(m,b+Y*.12f,199*i+j,1.8f);
            }
        }
    }else{
        V o{7.88f,4.77f,0};
        for(int i=0;i<3;i++){
            V n=unit({1,.21f*i,.28f*(i-1)});
            float r=3.6f+i*.74f;
            m.ring(o,n,r,r+.158f,.28f,i==1?enamel:bronze,128,0,2*pi,.031f);
            m.ring(o,n,r-.068f,r-.044f,.119f,amber,128);
        }
        for(int k=0;k<60;k++){
            V d=Y*cosf(k*pi/30)+Z*sinf(k*pi/30);
            m.block(o+d*4.1f,d*(k%5?.118f:.35f),X*.09f,cross(X,d)*.042f,k%5?gold:enamel);
        }
        for(float s:{-1.f,1.f})for(int j=0;j<5;j++){
            V p{-9.5f+j*3.51f,0,s*6.81f};
            m.pipe(p,p+Y*5.4f,.14f,iron);m.pipe(p+Y*5.4f,p+Y*7.34f+X*.95f-Z*(s*1.2f),.139f,gold);
            m.pipe(p+Y*7.34f+X*.95f-Z*(s*1.2f),p+Y*8.35f+X*1.57f-Z*(s*2.16f),.078f,amber);
        }
    }
}
inline void instruments(Mesh&m,Mesh& panes,const World&w){
    auto&g=w.net;auto&p=w.path;
    if(w.room==2){
        Prism prism(g.prism);
        for(int i=0;i<3;i++){
            V a=prism.v[i],b=prism.v[(i+1)%3],v=Y*.88f;
            panes.quad(a-v,a+v,b+v,b-v,glass);
            m.pipe(a-v,a+v,.029f,chrome);
            for(float s:{-1.f,1.f}){
                m.pipe(a+v*s,b+v*s,.044f,bronze);
                m.pipe(a+v*(s*.915f),b+v*(s*.915f),.012f,mint);
                m.cyl(a+v*s,Y,.09f,.181f,enamel,16);
                m.bolt(a+v*(1.115f*s),Y*s,.047f);
                m.pipe(a+v*s,prismOrigin+v*s,.027f,bronze);
            }
        }
        V select{-6.5f,2,-2.3f};
        m.ring(select,X,.51f,.67f,.21f,enamel,48,0,2*pi,.031f);
        m.ring(select,X,.46f,.51f,.228f,dye(g.filter));panes.sheet(select,Y*.329f,Z*.329f,glass);
        for(int j=0;j<3;j++){
            V u=Y*cosf((j-g.filter)*2*pi/3)+Z*sinf((j-g.filter)*2*pi/3);
            m.cyl(select+u*.612f,X,.079f,.254f,dye(j),12);
        }
        receiver(m,redPort,-X,p.L,.18f,0xff4631);receiver(m,bluePort,-X,p.U,.18f,0x1ebaff);
        for(float s:{-1.f,1.f}){
            V a{1.2f,1.63f,-4.45f+s*(.454f+g.door*.96f)};
            m.box(a,{.185f,3.22f,.904f},pine);
            m.box(a-Z*(s*.406f),{.22f,3.19f,.042f},g.door>=.99f?mint:rose);
            for(int j=0;j<7;j++)m.box(a+Y*(j*.43f-1.29f),{.204f,.041f,.78f},bronze);
        }
        m.ring(crank+Y*.26f,Z,.27f,.323f,.071f,g.pin?mint:amber);
        for(int j=0;j<3;j++){
            float a=j*pi*2/3+g.pin*.9f;
            V c=crank+Y*.26f;m.pipe(c,c+(X*cosf(a)+Y*sinf(a))*.28f,.03f,bronze);
        }
    }else{
        for(int b:{1,2}){
            V a=Network::pivot(b),n=g.face(b),t=unit(cross(Y,n));
            m.cyl(a-n*.091f,n,.795f,.17f,iron,72,.024f);
            m.ring(a-n*.171f,n,.56f,.63f,.054f,bronze);
            m.ring(a-n*.184f,n,.48f,.498f,.035f,dye(b));
            m.cyl(a-n*.214f,n,.343f,.113f,enamel,48,.02f);
            m.cyl(a-n*.282f,n,.272f,.082f,black);
            m.bolt(a-n*.336f,-n,.162f);
            for(int j=0;j<24;j++){
                V u=Y*cosf(j*pi/12)+t*sinf(j*pi/12);
                m.block(a-n*.18f+u*.697f,n*.029f,u*.052f,cross(n,u)*.027f,j%3?bronze:chrome);
            }
            m.cyl(a,n,.76f,.01f,spec,72);
            m.ring(a,n,.76f,.851f,.178f,gold,72,0,2*pi,.017f);
            m.ring(a+n*.08f,n,.812f,.826f,.034f,dye(b));
            for(int i=0;i<18;i++)m.bolt(a+n*.092f+(Y*cosf(i*pi/9)+t*sinf(i*pi/9))*.791f,n,.021f);
            for(float s:{-1.f,1.f}){
                m.pipe(a+t*(s*.86f),a+t*(s*.86f)-Y*.91f,.072f,enamel);
                m.cyl(a+t*(s*.88f),t,.172f,.18f,bronze);
                m.bolt(a+t*(s*.983f),t*s,.097f);
            }
            m.block(a-Y*.89f,Y*.064f,t*.92f,n*.09f,iron);
        }
        receiver(m,pilot,-X,p.motor,.36f,0xff4631);
        receiver(m,targetSun,-X,p.L+p.U,.54f,p.L>0&&p.U>0?0xffde9b:p.L>0?0xff4631:0x1ebaff);
        for(int j=0;j<2;j++)m.ring(targetSun,-X,.664f,.775f,.15f,(j?p.U>=.18f:p.L>=.36f)?dye(j+1):bronze,48,j*pi,(j+1)*pi);
        m.box(g.shade(),navy);
        for(int i=0;i<19;i++){
            V v{.012f,2-3.15f*g.shutter,.37f+i*.32f};
            m.box(v,{.068f,1.88f,.028f},i%4?bronze:blueLit);
        }
        V hub{7.69f,4.77f,0};
        for(int k=0;k<3;k++){
            float t=sat(w.dawn*1.68f-k*.307f);t=t*t*(3-2*t);
            float a=k*pi*2/3+.69f*t;
            V u=Y*cosf(a)+Z*sinf(a),v=cross(X,u);
            V c=hub+u*(1.42f+1.56f*t);
            for(int j=-4;j<=4;j++){
                V q=c+v*(j*.19f);
                m.block(q,u*(1.32f-.087f*abs(j)),v*.087f,X*.086f,j%3?iron:gold);
                m.block(q-X*.099f,u*(1.22f-.087f*abs(j)),v*.061f,X*.013f,t>.91f?amber:navy);
            }
            m.cyl(c-u*1.09f,X,.211f,.37f,bronze,24);
            m.bolt(c-u*1.09f-X*.214f,-X,.111f);
        }
        m.ring(hub+X*.22f,X,3.27f,3.34f,.143f,gold,96);
        m.cyl(hub-X*.2f,X,.394f,.15f,w.won?whiteHot:gold);
    }
}
}
