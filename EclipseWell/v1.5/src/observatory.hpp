#pragma once
#include "wake_mesh.hpp"
namespace arc{
const Material lilac=light(0xba91ff,1.38f),indigo{0x342955,.47f,.31f},plum{0x583875,.61f,.32f};
inline V corona(float a){return Y*cosf(a)+Z*sinf(a);}
inline void opticBench(Mesh&m){
    m.box({-1.f,-.33f,0},{18.5f,.52f,10.85f},voidM);
    for(int j=0;j<12;j++)for(int i=0;i<8;i++){
        V c{-9.5f+j*1.54f,-.061f,(i-3.5f)*1.35f};
        m.box(c,{1.523f,.12f,1.335f},(i==3||i==4)?indigo:deck);
        for(float s:{-1.f,1.f})m.box(c+Z*(s*.56f)+Y*.064f,{.48f,.008f,.016f},iron);
    }
    for(float s:{-1.f,1.f}){
        for(int i=0;i<14;i++){
            V p{-9.48f+i*1.32f,.16f,5.31f*s};
            m.box(p,{1.30f,.39f,.19f},indigo);
            m.box(p+Y*.21f,{1.16f,.04f,.11f},i%4?lilac:amber);
            m.cyl(p+Y*.53f,Y,.052f,1.11f,chrome,12);
            m.cyl(p+Y*1.13f,Y,.075f,.103f,bronze,12);
        }
        m.pipe({-9.5f,1.21f,5.31f*s},{7.72f,1.21f,5.31f*s},.037f,gold);
        V p{-2.03f,.082f,s*1.23f};
        m.box(p,{10.17f,.16f,.30f},black);
        m.box(p+Y*.079f,{10.14f,.045f,.15f},chrome);
        m.box(p+Y*.104f,{10.14f,.012f,.034f},lilac);
        for(int k=-26;k<=10;k++){
            V c{.25f*k,.013f,s*1.66f};
            m.box(c,{.025f,.022f,k%4?.12f:.32f},k%4?bronze:amber);
        }
        for(float x:{-7.2f,3.2f}){
            m.box({x,.1f,1.23f*s},{.33f,.22f,.5f},gold);
            m.cyl({x,.22f,1.23f*s},Y,.125f,.05f,black,16);
        }
        m.box({-1,.01f,2.59f*s},{17.1f,.02f,.042f},gold);
        for(int k=-5;k<5;k++){
            V c{k*1.75f,.014f,s*3.87f};
            m.ring(c,Y,.33f,.35f,.008f,bronze);
            m.ring(c,Y,.23f,.25f,.01f,lilac,28,0,pi*.74f);
        }
    }
    // One collimator with five independent exit pupils.
    V src{-8.28f,Afterglow::y,0};
    pedestal(m,src-X*.47f-Y*.69f,1.09f);
    m.box(src-X*.49f,{.51f,1.41f,2.63f},plum);
    for(float s:{-1.f,1.f}){
        m.box(src-X*.51f+Y*(s*.65f),{.68f,.13f,2.71f},enamel);
        m.box(src-X*.52f+Z*(s*1.34f),{.58f,1.18f,.09f},bronze);
        for(int i=-4;i<=4;i++)m.box(src-X*.52f+Y*(s*.735f)+Z*(i*.28f),{.42f,.03f,.14f},iron);
    }
    for(int i=-2;i<=2;i++){
        V c=src+Z*(i*.42f);
        m.cyl(c-X*.14f,X,.205f,.25f,chrome,28,.018f);
        m.ring(c-X*.02f,X,.136f,.198f,.052f,gold,28);
    }
    for(float x:{1.f,5.35f}){
        m.box({x,.035f,0},{.68f,.075f,4.04f},voidM);
        for(float s:{-1.f,1.f})m.box({x+.285f*s,.082f,0},{.032f,.02f,3.88f},lilac);
    }
}
inline void opticSky(Mesh&m,bool top){
    V hub{7.97f,2.1f,0};
    for(int j=0;j<3;j++){
        float r=3.55f+.36f*j;
        m.ring(hub+X*(.25f*j),X,r,r+.19f,.21f,j==1?bronze:indigo,96,0,2*pi,.03f);
        for(int k=0;k<24;k++){
            float a=pi*k/12;
            m.ring(hub+X*(.25f*j-.116f),X,r+.07f,r+.118f,.018f,k%3?lilac:amber,5,a,a+.226f);
        }
    }
    for(float s:{-1.f,1.f}){
        for(int i=0;i<7;i++){
            V c{-9.f+2.75f*i,0,5.85f*s};
            float h=top?.42f:2.4f+.97f*cosf(i*.96f);
            m.cyl(c+Y*(h*.5f),Y,.245f,h,indigo,8);
            m.cyl(c+Y*h,Y,.238f,.14f,gold,8);
            m.cyl(c+Y*(h+.115f),Y,.154f,.1f,lilac,8);
            if(!top)m.pipe(c+Y*h,c+Y*(h+.68f),.046f,chrome);
        }
    }
}
inline void lensRig(Mesh&m,Mesh& panes,const World&w){
    const auto& l=w.lens;
    V c=l.center();
    Material active=l.blue?blueLit:whiteHot;
    for(int i=-2;i<=2;i++)m.cyl({-8.28f,l.y,i*.42f},X,.134f,.032f,active,28);
    V base{l.x,.268f,0};
    m.box(base,{.76f,.152f,3.31f},iron);
    m.box(base+Y*.09f,{.28f,.05f,3.12f},bronze);
    m.ring(c,X,l.rim,1.724f,.195f,gold,72,0,2*pi,.021f);
    m.ring(c,X,1.712f,1.786f,.128f,indigo,72);
    for(float sign:{-1.f,1.f}){
        m.ring(c+X*(sign*.10f),X,1.668f,1.699f,.016f,active,72);
        for(int j=0;j<8;j++){
            float a=j*pi/4;
            m.ring(c,X,1.762f,1.863f,.22f,enamel,8,a,a+.33f,.017f);
            m.bolt(c+corona(a+.16f)*1.804f+X*(sign*.11f),X*sign,.028f);
        }
        // Sample the same spherical caps as the solver, with smooth analytic normals.
        V origin=c-X*(sign*(l.R-l.half));
        auto vertex=[&](int i,int j){
            float r=l.rim*i/12.f;V p=c+corona(j*pi/32)*r+X*(sign*l.surface(r));
            panes.pt(p,unit(p-origin),glass);
        };
        for(int i=0;i<12;i++)for(int j=0;j<64;j++){
            vertex(i,j);vertex(i+1,j);vertex(i+1,j+1);
            vertex(i,j);vertex(i+1,j+1);vertex(i,j+1);
        }
    }
    auto port=[&](V p,Material border,bool hit){
        m.ring(p,X,l.port,.207f,.056f,bronze,36);
        m.ring(p-X*.038f,X,.137f,.165f,.028f,hit?mint:border,36);
        m.cyl(p-X*.008f,X,l.port,.027f,hit?mint:voidM,36);
    };
    for(int i=0;i<2;i++){
        V f{i?5.35f:1.f,l.y-(i?0.f:l.drop*4.18f),0};
        if(!i&&l.drop>=1)continue;
        m.cyl(f+X*.079f,X,1.82f,.143f,indigo,72,.032f);
        m.ring(f,X,1.68f,1.862f,.212f,enamel,72,0,2*pi,.025f);
        m.ring(f-X*.107f,X,1.715f,1.755f,.031f,i?blueLit:amber,72);
        for(int j=0;j<48;j++){
            V d=corona(j*pi/24);
            m.block(f+d*1.52f-X*.006f,X*.016f,d*(j%4?.056f:.117f),cross(d,X)*.012f,j%4?chrome:gold);
        }
        if(!i)port(f,amber,l.open);
        else{
            port(f+Z*.58f,ice,w.won);
            port(f-Z*.58f,l.ghost?amber:iron,l.found);
        }
    }
    V core{7.31f,2.1f,0};
    for(int j=0;j<12;j++){
        float a=j*pi/6,b=a+.32f*w.dawn;
        V d=corona(b),q=cross(d,X);
        m.block(core+d*(2.52f+.43f*w.dawn),X*.108f,d*.46f,q*.14f,plum);
        m.block(core-X*.11f+d*(2.52f+.43f*w.dawn),X*.017f,d*.4f,q*.043f,w.won?(l.found?mint:whiteHot):lilac);
    }
    if(l.found)for(int k=0;k<5;k++)m.ring(core-X*(k*.056f),X,2.11f+.065f*k,2.13f+.065f*k,.024f,mint,72);
}
}
