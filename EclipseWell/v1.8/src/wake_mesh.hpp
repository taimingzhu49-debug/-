#pragma once
#include "station.hpp"
namespace arc{
// The vestibule is built from repeated pressure ribs, with an open service gantry.
inline void wakeFloor(Mesh&m){
    m.box({-1.2f,-.28f,0},{18.8f,.42f,12.2f},voidM);
    for(int j=-4;j<4;j++)for(int i=-7;i<5;i++){
        V p{1.5f*i+.75f,-.046f,1.5f*j+.75f};
        m.box(p,{1.485f,.092f,1.485f},abs(p.z)<1?deck:navy);
        for(float side:{-1.f,1.f})m.box(p+Z*(side*.678f)+Y*.047f,{.34f,.003f,.017f},iron);
    }
    for(float side:{-1.f,1.f}){
        m.box({-1,.009f,side*.82f},{17,.01f,.041f},bronze);
        m.box({-1,.009f,side*4.68f},{17,.01f,.18f},black);
        for(int i=-6;i<=4;i++){
            m.box({i*1.5f,.015f,side*.82f},{.55f,.012f,.025f},mint);
            m.box({i*1.5f,.015f,side*4.68f},{1.36f,.012f,.047f},ice);
        }
        m.box({5.45f,2.09f,side*3.57f},{.42f,4.18f,4.86f},navy);
        for(int j=0;j<6;j++){
            float z=side*(1.55f+.8f*j);
            m.box({5.22f,2.02f,z},{.043f,3.91f,.774f},j%3==1?iron:black);
            for(int k=0;k<5;k++)m.box({5.18f,.26f+.063f*k,z},{.04f,.032f,.58f},chrome);
        }
        V jamb{5.09f,1.85f,1.25f*side};
        m.box(jamb,{.29f,3.7f,.22f},enamel);
        m.box(jamb-X*.15f,{.04f,3.56f,.094f},bronze);
        m.pipe({4.94f,0,side*3.06f},{4.94f,3.95f,side*3.06f},.091f,copper);
        m.box({6.66f,1.85f,1.27f*side},{2.75f,3.7f,.19f},iron);
        for(int j=0;j<4;j++)m.box({5.61f+j*.61f,1.72f,1.15f*side},{.043f,3.36f,.04f},mint);
    }
    m.box({5.44f,3.97f,0},{.52f,.76f,2.5f},iron);
    m.box({7.94f,1.88f,0},{.17f,3.76f,2.54f},whiteHot);
    V p=wakePanel;
    pedestal(m,p-Y*.4f,.48f);
    m.cyl(p,Y,.31f,.8f,pine,8,.046f);
    for(float h:{-.3f,.25f})m.cyl(p+Y*h,Y,.345f,.062f,bronze,32,.012f);
    m.cyl(p+Y*.34f,Y,.36f,.095f,enamel,32,.024f);
    for(int j=0;j<12;j++){
        V d=heading(j*30.f);
        m.pipe(p+d*.319f-Y*.22f,p+d*.319f+Y*.186f,.018f,chrome);
    }
    inlet(m,wakeSource,-Z,0);pedestal(m,wakeSource+Z*.4f-Y*.47f,.59f);
    pedestal(m,wakePivot-Y*.785f,.94f);
    for(int j=0;j<48;j++){
        V d=heading(7.5f*j);
        m.block(wakePivot-Y*1.664f+d*1.05f,d*(j%4?.042f:.10f),Y*.009f,cross(d,Y)*.011f,j%4?gold:mint);
    }
}
inline void wakeShell(Mesh&m,bool top){
    for(float s:{-1.f,1.f}){
        m.box({-1,.45f,s*5.91f},{18,.9f,.21f},iron);
        m.pipe({-10,.95f,s*5.84f},{7,.95f,s*5.84f},.054f,gold);
        m.box({-1,.7f,s*5.79f},{18,.05f,.026f},ice);
    }
    if(top)return;
    V hub{0,1.55f,0};
    for(float x:{-9.95f,-5.64f,-1.33f,2.98f,5.68f}){
        V c=hub+X*x;
        m.ring(c,X,5.78f,6.25f,.34f,iron,16,0,2*pi,.045f);
        for(float s:{-1.f,1.f}){
            m.ring(c+X*(s*.18f),X,5.74f,5.86f,.027f,bronze,16);
            for(int j=0;j<16;j++){
                float t=j*pi/8;
                m.ring(c+X*(s*.2f),X,5.84f,5.89f,.016f,j%4?mint:amber,1,t+.032f,t+pi/8-.032f);
            }
        }
    }
    for(int i=0;i<9;i++){
        V d=Y*sinf(i*pi/8)+Z*cosf(i*pi/8);
        m.pipe(hub+d*6.09f-X*10,hub+d*6.09f+X*5.8f,.104f,chrome);
        m.pipe(hub+d*5.98f-X*10,hub+d*5.98f+X*5.8f,.038f,bronze);
    }
    for(int j=0;j<4;j++){
        V c=V{5.82f,1.32f,0};
        m.ring(c,X,3.49f+j*.28f,3.72f+j*.28f,.22f,j%2?bronze:iron,80);
        m.ring(c-X*.13f,X,3.54f+j*.28f,3.58f+j*.28f,.03f,j%2?amber:mint,80);
    }
}
inline void wakeRig(Mesh&m,const World&w){
    V p=wakePivot,n=w.wakeNormal(),u=cross(n,Y);
    m.cyl(p-n*.089f,n,.742f,.153f,black,64,.022f);
    m.cyl(p-n*.005f,n,.70f,.01f,spec,72);
    m.ring(p,n,.697f,.74f,.062f,gold,72);
    m.ring(p-n*.065f,n,.735f,.821f,.17f,enamel,72,0,2*pi,.02f);
    m.ring(p-n*.16f,n,.43f,.70f,.042f,bronze,64);
    m.ring(p-n*.178f,n,.519f,.543f,.021f,w.lever?mint:iron,64);
    for(int j=0;j<12;j++){
        V d=Y*sinf(j*pi/6)+u*cosf(j*pi/6);
        m.bolt(p+d*.774f+n*.021f,n,.022f);
        m.bolt(p+d*.646f-n*.187f,-n,.029f);
    }
    for(float s:{-1.f,1.f}){
        V h=p+u*(.872f*s);
        m.cyl(h,u,.158f,.255f,chrome,24,.016f);
        m.pipe(h,h-Y*.73f,.06f,bronze);
        m.pipe(h-Y*.73f,p-Y*.78f,.058f,iron);
    }
    m.cyl(wakePanel+Y*.403f,Y,.279f,.048f,w.lever?mint:amber);
    m.ring(wakePanel,Y,.335f,.35f,.087f,w.lever?mint:amber);
    if(!w.lever)m.cyl(wakeSource-Z*.08f,Z,.361f,.04f,iron);
    receiver(m,wakeGoal,-X,w.path.U,.75f);
    V door{5.37f,1.8f+3.68f*w.bridge,0};
    m.box(door,{.26f,3.6f,2.28f},black);
    for(float s:{-1.f,1.f}){
        m.box(door-X*.14f+Z*(s*.57f),{.04f,3.42f,1.065f},pine);
        m.box(door-X*.17f+Z*(s*.05f),{.032f,3.45f,.024f},w.latched?mint:amber);
        m.box({4.92f,1.81f,s*1.254f},{.034f,3.49f,.052f},w.latched?mint:amber);
        if(w.latched)for(int i=1;i<=6;i++)m.pipe({i-.22f,.038f,s*.24f},{float(i),.038f,0},.02f,mint);
    }
    m.cyl(door-X*.2f,X,.44f,.095f,black,48,.023f);
    m.ring(door-X*.26f,X,.35f,.41f,.058f,bronze);
    m.ring(door-X*.268f,X,.24f,.26f,.048f,w.latched?mint:amber);
}
}
