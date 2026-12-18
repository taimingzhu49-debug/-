#pragma once
#include "devices.hpp"
namespace arc{
constexpr V irisAt{8.25f,5.67f,-1.92f};
inline void rail(Mesh&m,V a,V b,float h=.91f){
    int count=std::max(1,int(ceilf(len(b-a)/1.55f)));
    for(int i=0;i<=count;i++){
        V p=mix(a,b,float(i)/count);
        m.cyl(p+Y*(h*.5f),Y,.027f,h,bronze,8);
        m.cyl(p+Y*.06f,Y,.056f,.12f,iron,8);
        m.cyl(p+Y*h,Y,.039f,.072f,gold,8);
    }
    m.pipe(a+Y*h,b+Y*h,.032f,gold);
    m.pipe(a+Y*(h*.49f),b+Y*(h*.49f),.018f,iron);
}
inline void bridgeDeck(Mesh&m,float f){
    // 六片刚性桥面从箱体依次滑出，最后才升起栏杆。
    const float x=sat(f*1.18f), travel=x*x*(3-2*x),d=3.10f*travel;
    const float height=sat((f-.78f)*4.54f);
    for(int i=0;i<6;i++){
        float progress=sat(6*travel-i);
        V p{-1.55f+d-(i+.5f)*3.10f/6,-.09f-(1-progress)*.24f,lane};
        if(p.x<-2.16f)continue;
        m.box(p,{.51f,.163f,1.88f},enamel);
        m.box(p-Y*.127f,{.512f,.091f,1.93f},black);
        m.box(p+Y*.085f,{.48f,.014f,1.43f},bright);
        for(float s:{-1.f,1.f}){
            V t=p+Z*(s*.84f);
            m.box(t,{.513f,.182f,.172f},bronze);
            m.box(t+Y*.093f,{.32f,.013f,.032f},height>.95f?ice:amber);
            m.cyl(t+Z*(s*.12f),Z,.064f,.046f,iron,12);
            for(float h:{-.193f,.193f})m.bolt(t+X*h+Y*.096f,Y,.029f);
        }
    }
    for(float s:{-1.f,1.f}){
        V p{-1.55f,0,lane+s*.90f};
        m.box(p+X*(d/2)-Y*.514f,{std::max(.02f,d),.092f,.119f},black);
        for(int i=0;i<4;i++){
            V center=p+X*(d*(i+.5f)*.25f)-Y*.353f;
            for(float sign:{-1.f,1.f}){
                V a=X*(d*.125f)+Y*(.159f*sign);
                m.pipe(center-a,center+a,.043f,iron);
            }
            m.cyl(center,Z,.072f,.132f,gold,12);
        }
        m.cyl(p+X*d-Y*.225f,Z,.1f,.15f,chrome,16);
        if(height>.015f)rail(m,p,p+X*d,.91f*height);
        if(d<3.09f)m.box(p-Z*(s*.41f)+Y*(.49f*(1-height)),{.074f,.065f,.86f},bronze);
    }
}
inline void floorAndRig(Mesh&m){
    // 两岸甲板与井壁。
    for(float s:{-1.f,1.f}){
        for(int i=0;i<(s>0?5:6);i++)for(int j=0;j<10;j++){
            V p{s*(2.3f+i*1.5f),-.111f,-6.3f+j*1.4f};
            m.box(p,{1.49f,.22f,1.39f},deck);
        }
        m.box({s*(s>0?5.22f:5.97f),-.32f,0},{s>0?7.4f:8.9f,.186f,14},black);
        m.box({s*1.65f,-4.5f,0},{.20f,8.99f,14},navy);
        for(int i=-5;i<=5;i++){
            V q{s*1.46f,-4.7f,i*1.25f};
            m.box(q,{.21f,8.55f,.18f},iron);
            m.box(q-X*(s*.115f),{.032f,6.16f,.064f},ice);
            for(int j=0;j<3;j++)m.box(q+Y*(2.9f*j-2.86f),{.36f,.224f,.31f},black);
        }
        rail(m,{s*1.65f,0,-6.94f},{s*1.65f,0,lane-1});
        rail(m,{s*1.65f,0,lane+1},{s*1.65f,0,6.94f});
        m.box({s*1.7f,.006f,lane},{.28f,.016f,1.9f},black);
        for(int i=-5;i<=5;i++)m.block({1.7f*s,.018f,lane+i*.168f},{.138f,0,.059f},Y*.004f,Z*.047f,bronze);
        m.box({s*4.51f,.002f,lane-1.04f},{5.73f,.01f,.044f},gold);
        m.box({s*4.51f,.002f,lane+1.04f},{5.73f,.01f,.044f},gold);
        // 地面嵌入式机务格栅
        for(int j=0;j<2;j++){
            V q{s*5.67f,.005f,j?4.7f:-4.7f};
            m.box(q,{7.56f,.013f,.34f},black);
            for(int i=-37;i<=37;i++)m.box(q+X*(i*.1f)+Y*.01f,{.026f,.014f,.31f},iron);
        }
    }
    for(float s:{-1.f,1.f}){
        m.box({0,-4.5f,6.98f*s},{3.18f,9.f,.15f},navy);
        for(float x:{-1.f,0.f,1.f}){
            m.box({x,-4.5f,6.86f*s},{.11f,8.96f,.13f},iron);
            m.box({x,-3.46f,6.78f*s},{.045f,6.f,.031f},ice);
        }
        for(int i=0;i<4;i++){
            V center{s*(2.66f+i*1.15f),.009f,lane};
            for(float side:{-1.f,1.f})
                m.block(center+Z*(.109f*side),X*.023f,Y*.002f,{-.105f,0,.109f*side},bronze);
        }
        for(float x:{-8.84f,-2.22f,3.14f,6.92f}){
            V p{x,0.f,s*5.96f};
            m.box(p+Y*.17f,{1.01f,.34f,.6f},black);
            m.box(p+Y*.37f,{.93f,.06f,.57f},chrome);
            m.box(p+Y*.646f,{.78f,.52f,.45f},navy);
            for(int j=0;j<6;j++)m.box(p+Y*(.47f+j*.075f)-Z*(s*.25f),{.67f,.026f,.07f},iron);
            m.box(p+Y*.93f,{.85f,.086f,.52f},bronze);
            m.box(p+Y*.98f,{.54f,.034f,.12f},ice);
        }
    }
    m.box({0,-9.07f,0},{3.16f,.13f,14},black);
    for(V p:{V{-8.4f,.006f,0},V{5.2f,.006f,0},V{5.2f,.006f,3}}){
        for(float r:{.695f,1.16f,1.225f})m.ring(p,Y,r,r+.016f,.005f,bronze,80);
        for(int i=0;i<48;i++){
            V a=heading(i*7.5f);m.block(p+a*1.044f,Y*.003f,a*(i%4?.028f:.08f),cross(a,Y)*.01f,i%4?iron:gold);
        }
    }
    for(float s:{-1.f,1.f}){
        V base{s*1.976f,0,lane};
        for(float sign:{-1.f,1.f}){
            V edge=base+Z*(sign*1.113f);
            m.cyl(edge+Y*.173f,Y,.141f,.346f,black,20,.024f);
            m.cyl(edge+Y*.346f,Y,.138f,.057f,gold,20);
            m.cyl(edge+Y*.392f,Y,.09f,.038f,ice,20);
        }
        // 两条弧形装饰带把校准刻度一直延伸到近岸。
        for(float r:{4.14f,4.21f})m.ring({0,.009f,0},Y,r,r+.019f,.004f,bronze,40,s>0?-.99f:pi-.99f,s>0?.99f:pi+.99f);
        for(int j=-16;j<=16;++j){
            V a=heading(j*3.45f)*s;
            m.block(a*4.062f+Y*.009f,Y*.003f,a*(j%4?.023f:.063f),cross(a,Y)*.009f,bronze);
        }
    }
    for(int k=0;k<2;++k){
        V q{k?6.5f:-8.6f,0,-3.95f};
        for(int j=0;j<6;j++)m.box(q+X*(j*.12f)+Y*.014f,{.032f,.01f,.336f},j==3?gold:iron);
    }
    fixedRig(m);
}
inline void enclosure(Mesh&m){
    m.box({-10.54f,1.63f,0},{.22f,3.26f,14.1f},navy);
    m.box({-10.54f,3.27f,0},{.24f,.06f,14.1f},gold);
    for(float s:{-1.f,1.f}){
        m.box({-1,1.56f,s*7.04f},{19.1f,3.12f,.16f},navy);
        m.box({-1,3.14f,s*7.04f},{19.1f,.068f,.20f},gold);
        for(int i=0;i<6;i++){
            V p{-10.15f+i*3.06f,2.45f,s*6.79f};
            m.box(p,{.35f,.70f,.19f},black);m.box(p-Z*(s*.12f),{.105f,.54f,.049f},amber);
            m.box(p-Y*.87f+Z*(s*.10f),{.47f,3.12f,.11f},iron);
        }
    }
    m.box({8.55f,1.56f,0},{.20f,3.12f,14.2f},navy);
    m.box({8.55f,3.14f,0},{.22f,.068f,14.2f},gold);
}
inline void dome(Mesh&m){
    m.box({-10.54f,4,0},{.15f,12,14},navy);
    m.box({8.57f,4,0},{.18f,12,14},navy);
    for(float x:{-10.38f,8.414f})for(int i=-6;i<=6;++i){
        m.box({x,4,i*1.07f},{.095f,10,1.035f},navy);
        m.box({x-.058f,4,i*1.07f+.527f},{.05f,10,.038f},iron);
    }
    // 天窗、弧形肋骨和高空维护廊
    for(float s:{-1.f,1.f}){
        m.box({-1,1.59f,s*7.08f},{19.3f,4.83f,.16f},navy);
        for(int i=0;i<13;i++){
            float x=-10.15f+1.53f*i;
            m.box({x,4.59f,s*6.96f},{.092f,9.81f,.147f},iron);
            m.box({x,1.88f,s*6.83f},{.039f,3.7f,.033f},bronze);
            if(i%2==0){
                m.box({x,2.45f,s*6.79f},{.35f,.69f,.19f},black);
                m.box({x,2.45f,s*6.672f},{.125f,.50f,.050f},amber);
            }
        }
        m.box({-.91f,3.97f,s*6.25f},{19.06f,.22f,1.49f},iron);
        m.box({-.91f,3.923f,s*5.49f},{19.06f,.055f,.035f},bronze);
        rail(m,{-10.35f,4.09f,5.55f*s},{8.43f,4.09f,5.55f*s});
        for(int i=0;i<6;i++){
            V p{-8.64f+i*3.03f,3.89f,s*5.7f};
            m.pipe(p,p-Y*.97f+Z*(1.21f*s),.074f,bronze);
        }
        for(float y:{.18f,3.58f,8.68f}){
            m.box({-1,y,6.92f*s},{19.01f,.124f,.13f},bronze);
            m.box({-1,y+.079f,6.82f*s},{19.01f,.024f,.039f},y>1?amber:ice);
        }
    }
    for(float x:{-9.98f,-6.49f,-3.35f,1.97f,5.55f,8.03f}){
        // 上半圆取轴向 -X 的后半圈。
        V c{x,3.26f,0};
        m.ring(c,-X,6.17f,6.65f,.42f,enamel,72,pi,2*pi,.041f);
        m.ring(c,-X,6.09f,6.16f,.28f,bronze,72,pi,2*pi);
        m.ring(c,-X,6.066f,6.093f,.073f,light(0xffd793,.73f),72,pi,2*pi);
        for(int i=0;i<=16;i++){
            float a=i*pi/16;
            V u=Z*cosf(a)+Y*sinf(a),v=cross(u,X);
            V p=c+u*6.404f;
            m.block(p,X*.24f,u*.245f,v*.042f,iron);
            m.block(p-X*.248f,X*.014f,u*.16f,v*.035f,gold);
            if(i%4==0){
                V foot=p-u*.326f;
                m.block(foot,X*.231f,u*.087f,v*.213f,black);
                m.block(foot-u*.095f,X*.168f,u*.015f,v*.146f,light(0xffd5a4,1.07f));
            }
        }
        for(float s:{-1.f,1.f}){
            m.box({x,1.63f,s*6.41f},{.43f,3.26f,.48f},enamel);
            m.box({x,.475f,s*6.41f},{.59f,.95f,.66f},iron);
            m.box({x,1.01f,s*6.41f},{.56f,.124f,.61f},gold);
            m.box({x,2.19f,s*6.15f},{.069f,1.96f,.023f},bronze);
            m.box({x,3.27f,s*6.4f},{.56f,.21f,.60f},iron);
            m.box({x,3.14f,s*6.4f},{.54f,.052f,.57f},bronze);
            for(float h:{1.26f,2.94f})m.bolt({x-.222f,h,s*6.4f},-X,.056f);
        }
    }
    for(float z:{-4.4f,-2.2f,0.f,2.2f,4.4f}){
        float y=3.26f+sqrtf(6.67f*6.67f-z*z);
        m.box({-1,y,z},{19,.17f,.135f},iron);
    }
    for(float s:{-1.f,1.f}){
        for(int j=0;j<3;j++){
            float z=s*(6.718f+.071f*j);
            m.pipe({-9.98f,3.52f-j*.098f,z},{8.22f,3.52f-j*.098f,z},.042f,j==0?bronze:iron);
        }
        for(int k=0;k<5;++k){
            float x=-9.97f+k*3.1f;
            V p{x,3.83f,5.93f*s};
            m.cable(p,p+X*.76f-Y*.86f,p+X*2.66f-Y*.57f,p+X*3.11f,.034f,black);
        }
    }
    // 远墙机械虹膜外圈
    V c=irisAt;
    m.sheet(c,Z*3.115f,Y*3.115f,iris);
    m.ring(c,X,3.10f,3.69f,.23f,black,144,0,2*pi,.046f);
    for(float r:{3.14f,3.28f,3.59f,3.69f}){
        m.ring(c-X*.137f,X,r,r+.05f,.115f,bronze,144,0,2*pi,.013f);
    }
    m.ring(c-X*.186f,X,3.121f,3.143f,.043f,amber,144);
    for(int i=0;i<96;i++){
        float a=i*pi/48;V u=Z*cosf(a)+Y*sinf(a),t=cross(u,X);
        m.block(c+u*3.43f-X*.126f,X*.018f,u*(i%4?.045f:.136f),t*.012f,gold);
        if(i%8==0){
            V q=c-X*.19f+u*3.67f;
            m.block(q,X*.098f,u*.226f,t*.141f,iron);
            m.block(q-X*.106f,X*.03f,u*.174f,t*.073f,gold);
            m.bolt(q-X*.15f,-X,.066f);
        }
    }
    for(int i=0;i<12;i++){
        float a=i*pi/6;V dir=Y*cosf(a)+Z*sinf(a),tan=cross(dir,X);
        V p=c-X*.232f+dir*3.38f;
        m.block(p,X*.114f,dir*.173f,tan*.179f,iron);
        m.cyl(p-X*.134f,X,.133f,.091f,gold,20,.018f);
        m.cyl(p-X*.178f,X,.085f,.036f,voidM,20);
        m.bolt(p-X*.196f,-X,.048f);
        m.pipe(p-X*.031f+tan*.2f,p-X*.031f+tan*.67f,.037f,gold);
    }
    for(float x:{-9.94f,7.92f})for(float z:{-5.74f,2.01f,5.89f}){
        m.box({x,1.42f,z},{.4f,2.84f,.21f},bronze);
        m.box({x-.22f,1.42f,z},{.046f,2.56f,.046f},amber);
    }
}
}
