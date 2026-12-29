#pragma once
#include "mesh.hpp"
namespace arc {
inline void illuminator(Mesh& m){
    const V o=source-X*.79f;
    m.box({o.x,.07f,0},{1.26f,.14f,1.54f},black);
    m.box({o.x,.163f,0},{1.14f,.055f,1.39f},chrome);
    m.cyl({o.x,.235f,0},Y,.54f,.1f,iron,64,.02f);
    m.ring({o.x,.30f,0},Y,.41f,.50f,.06f,bronze,64);
    for(float s:{-1.f,1.f}){
        for(float t:{-1.f,1.f})m.bolt({o.x+s*.46f,.203f,t*.60f},Y,.06f);
        V p=o+Z*(s*.54f);
        m.box(p-Y*.59f,{.31f,1.12f,.128f},iron);
        m.box(p-Y*.54f+Z*(s*.071f),{.155f,.78f,.025f},black);
        for(float t:{-1.f,1.f})m.pipe(p-Y*1.16f+X*(.37f*t),p-Y*.56f+X*(.11f*t),.063f,iron);
        m.cyl(p,Z,.239f,.188f,enamel,48,.024f);
        m.cyl(p+Z*(s*.103f),Z,.18f,.044f,bronze,48,.012f);
        m.cyl(p+Z*(s*.133f),Z,.138f,.029f,black);
        for(int i=-1;i<=1;i++)m.box(p+Z*(s*.15f)+X*(i*.055f),{.025f,.092f,.009f},ice);
    }
    m.cyl(o-X*.09f,X,.445f,1.17f,voidM,80);
    for(int i=0;i<11;i++)m.ring(o-X*(.216f+.037f*i),X,.435f,.50f,.016f,iron,64);
    m.cyl(o-X*.655f,X,.49f,.135f,enamel,80,.026f);
    m.cyl(o-X*.74f,X,.33f,.085f,black,48,.015f);
    m.cyl(o-X*.83f,X,.148f,.18f,bronze,24,.025f);
    m.cable(o-X*.89f,o-X*1.49f,o-X*1.26f-Y*1.19f-Z*.68f,o-Y*1.32f-Z*.53f,.047f,voidM);
    for(int i=0;i<12;i++){
        float a=i*pi/6;
        m.ring(o+X*.118f,X,.426f,.514f,.59f,enamel,8,a+.009f,a+pi/6-.009f,.025f);
        V u=Y*cosf(a)+Z*sinf(a);
        m.bolt(o+X*.35f+u*.516f,u,.023f);
    }
    m.ring(o+X*.43f,X,.35f,.51f,.055f,gold,80,0,2*pi,.01f);
    m.cyl(o+X*.535f,X,.448f,.148f,iron,72,.026f);
    m.ring(o+X*.64f,X,.33f,.433f,.14f,bronze,80,0,2*pi,.012f);
    m.ring(o+X*.718f,X,.30f,.382f,.08f,black,72);
    m.ring(o+X*.762f,X,.358f,.37f,.009f,amber,80);
    for(int j=0;j<20;++j){
        float t=pi*j/10;
        V v=Y*cosf(t)+Z*sinf(t);
        m.bolt(o+X*.773f+v*.343f,X,.014f);
        float a=t+pi*.007f;
        m.ring(o+X*.595f,X,.442f,.464f,.087f,j%5?iron:gold,5,a,a+.265f,.006f);
    }
    for(int i=0;i<12;i++){
        auto blade=[&](float j,float r){return o+X*.765f+(Z*cosf(j)+Y*sinf(j))*r;};
        float a=i*pi/6;
        m.quad(blade(a,.32f),blade(a+.51f,.32f),blade(a+1.06f,.127f),blade(a+.55f,.127f),i%2?iron:black);
    }
    m.ring(source-X*.018f,X,.132f,.151f,.025f,gold,64);
    for(float s:{-1.f,1.f}){
        m.pipe(o-X*.39f+Y*.502f+Z*(s*.146f),o+X*.23f+Y*.502f+Z*(s*.146f),.027f,bronze);
        m.box(o+Y*.521f+Z*(s*.146f),{.19f,.052f,.079f},iron);
        m.bolt(o+Y*.553f+Z*(s*.146f),Y,.021f);
    }
    m.cyl(source-X*.012f,X,.15f,.024f,whiteHot,64);
}
inline void receiver(Mesh& m,V p,V n,float power,float threshold,unsigned tint=0xffb34b){
    V right=unit(cross(n,Y));
    m.cyl(p-n*.139f,n,.663f,.235f,enamel,64,.035f);
    m.cyl(p-n*.28f,n,.54f,.079f,black,48);
    m.ring(p-n*.31f,n,.36f,.465f,.058f,bronze,48);
    m.cyl(p-n*.02f,n,.615f,.039f,voidM,64);
    m.ring(p+n*.009f,n,.49f,.51f,.045f,gold,64,0,2*pi,.005f);
    // Inset optical seal and four brushed retaining arcs.
    bool live=power>=threshold;
    m.ring(p+n*.015f,n,.469f,.482f,.018f,power>0?light(tint,1.65f):chrome,80);
    for(int k=0;k<4;k++){
        float start=k*pi/2+.075f;
        m.ring(p+n*.003f,n,.618f,.658f,.045f,iron,20,start,start+1.42f,.006f);
        m.ring(p+n*.029f,n,.634f,.644f,.008f,live?light(0x54ffd4,1.5f):chrome,16,start+.19f,start+1.24f);
    }
    m.ring(p+n*.004f,n,.598f,.619f,.033f,bronze,64);
    for(int i=0;i<40;i++){
        float a=i*pi/20+pi*.5f;
        m.ring(p+n*.008f,n,.522f,.59f,.018f,i<40*power?light(tint,1.13f):navy,3,a+.013f,a+pi/20-.013f);
        if(i%5==0)m.bolt(p+(right*cosf(a)-Y*sinf(a))*.638f-n*.017f,n,.022f);
    }
    float a=threshold*pi*2+pi*.5f;
    m.ring(p+n*.027f,n,.506f,.66f,.035f,whiteHot,3,a-.03f,a+.03f);
    for(int j=-5;j<=5;++j)for(int i=-5;i<=5;i++){
        V q=right*((i+.5f*(j%2))*.08314f)+Y*(j*.072f);
        if(len(q)>.454f)continue;
        m.ring(p+q,n,.043f,.048f,.018f,iron,6,pi/6,2*pi+pi/6);
        if(power>0){
                float gain=.28f+power*.44f+.42f*sat(1-len(q)*2.15f);
                m.cyl(p+q+n*.003f,n,.042f,.009f,light(tint,gain),6);
            }
    }
    for(float s:{-1.f,1.f})m.box(p+right*(.095f*s)+Y*.643f,{.11f,.125f,.17f},bronze);
}
inline void receiverStand(Mesh& m,V p,V n){
    V o=p-n*.217f;o.y=0;
    m.cyl(o+Y*.079f,Y,.47f,.158f,iron,36,.026f);
    m.cyl(o+Y*.178f,Y,.37f,.058f,bronze);
    m.cyl(o+Y*(p.y*.5f),Y,.142f,p.y,black);
    m.cyl(o+Y*.44f,Y,.213f,.49f,enamel,24,.025f);
    for(float s:{-1.f,1.f})m.cyl(o+Z*(s*.153f)+Y*(p.y*.5f),Y,.038f,p.y,bronze,10);
    for(float h=.78f;h<p.y-.52f;h+=.8f)m.cyl(o+Y*h,Y,.188f,.085f,chrome);
}
inline void fixedRig(Mesh&m){
    illuminator(m);
    receiverStand(m,low,-X);receiverStand(m,high,upperNormal());
    m.box({-5,.13f,.56f},{1.23f,.26f,2.23f},black);
    for(float s:{-1.f,1.f}){
        m.box({-5+s*.352f,.293f,.56f},{.074f,.076f,2.14f},chrome);
        m.box({-5+s*.535f,.267f,.56f},{.039f,.026f,2.14f},bronze);
        for(int i=0;i<12;i++)m.bolt({-5+s*.535f,.29f,-.43f+i*.18f},Y,.019f);
        m.box({-5+.16f*s,3.02f,1.07f},{.14f,6.04f,.21f},iron);
        m.cyl({-5+s*.16f,3.08f,.944f},Y,.043f,5.82f,chrome,12);
        m.box({-5+s*.207f,3.02f,1.187f},{.032f,5.89f,.045f},gold);
        m.box({-5+s*.207f,3.02f,.957f},{.023f,5.72f,.03f},ice);
    }
    for(float h:{3.2f,5.2f,6.04f})m.box({-5,h,1.05f},{.6f,.127f,.32f},bronze);
    for(int i=0;i<24;i++)m.cyl({-5,2.96f+.106f*i,1.038f},Y,.084f,.045f,chrome,12);
    m.box({-2,.015f,0},{.8f,.035f,1.62f},voidM);
    for(float s:{-1.f,1.f})m.box({-2+.38f*s,.048f,0},{.056f,.094f,1.62f},bronze);
    m.box({lock.x,.12f,lock.z},{.79f,.24f,.72f},iron);
    m.cyl({lock.x,.46f,lock.z},Y,.226f,.59f,enamel);
    m.cyl(lock-Y*.19f,Z,.29f,.51f,black,32,.025f);
    m.ring(lock-Y*.19f,Z,.224f,.275f,.54f,bronze);
    for(auto b:gate)m.box(b,navy);
    m.box(lintel,navy);
    for(float x:{-.12f,.12f}){
        float side=x<0?-1.f:1.f;
        for(int i=0;i<4;++i){
            V p{x,3.835f,-.337f+i*1.04f};
            m.box(p,{.047f,1.22f,.94f},black);
            m.box(p+X*(side*.032f),{.016f,1.123f,.88f},iron);
            m.box(p+X*(side*.046f),{.021f,1.028f,.792f},navy);
            for(float hz:{-.53f,.53f})for(float z:{-.39f,.39f})m.bolt(p+Y*hz+Z*z+X*(side*.057f),X*side,.027f);
        }
        for(float h:{2.94f,5.76f})for(int i=0;i<36;i++)
            m.box({x,h,-.768f+i*.11f},{.068f,i%5==0?.125f:.052f,.014f},gold);
        for(auto p:{V{x,1.4f,0},V{x,5.2f,1.5f}}){
            float r=p.z>0?.42f:.37f;
            for(float s:{-1.f,1.f}){
                m.box(p+Y*(s*r),{.052f,.043f,r*2},gold);
                m.box(p+Z*(s*r),{.052f,r*2,.043f},gold);
            }
        }
        for(int i=0;i<9;i++)m.box({x,3.81f,-.77f+i*.485f},{.032f,1.886f,.019f},iron);
        m.box({x,3.13f,1.2f},{.03f,.041f,4.19f},bronze);
        m.box({x,4.57f,1.2f},{.03f,.041f,4.19f},bronze);
    }
    for(float z:{-.97f,3.39f}){
        m.box({0,1.15f,z},{.27f,9.73f,.14f},iron);
        m.box({-.15f,2.93f,z},{.038f,5.89f,.041f},amber);
    }
}
inline void movingRig(Mesh&m,Mesh& windows,const World&w){
    auto&g=w.rig;
    V p=g.plate();
    m.box(p-Y*1.014f,{.92f,.12f,.935f},enamel);
    m.box(p-Y*1.01f-Z*.515f,{.41f,.116f,.17f},gold);
    V a=unit(X+Y);
    for(float s:{-1.f,1.f}){
        m.box(p-Y*.965f+X*(.332f*s),{.15f,.085f,.832f},iron);
        m.box(p-Y*.918f+X*(.332f*s),{.042f,.011f,.74f},bronze);
        for(int i=0;i<7;i++)m.box(p-Y*.941f+Z*(i*.075f-.225f),{.37f,.021f,.021f},black);
        m.box(p-Y*.99f-Z*.57f+X*(s*.15f),{.105f,.131f,.129f},gold);
        m.pipe(p-Y*.934f+X*(s*.31f),p-Y*.32f+Z*(s*.41f),.032f,chrome);
        V q=p+Z*(s*.431f);
        m.pipe(q-Y*.98f,q,.055f,iron);
        m.cyl(q,Z,.109f,.10f,bronze,24,.014f);
        m.cyl(q+Z*(s*.06f),Z,.065f,.027f,chrome,20);
        m.pipe(p+Z*(s*.392f)-a*.53f,p+Z*(s*.392f)+a*.53f,.02f,bronze);
        m.pipe(p-Z*.392f+a*(s*.53f),p+Z*.392f+a*(s*.53f),.012f,ice);
    }
    windows.sheet(p,Z*.39f,a*.53f,glass);
    p=g.mirror();V n=g.mirrorN(),axis=unit(cross(n,Y));
    // 镜背的驱动器与电机，引线随升降组件一起移动。
    V tangent=unit(cross(n,axis));
    for(int j=0;j<16;++j){
        V u=axis*cosf(pi*j/8)+tangent*sinf(pi*j/8);
        m.bolt(p-n*.116f+u*.586f,-n,.033f);
        m.bolt(p+n*.041f+u*.686f,n,.016f);
        if(j%2==0)m.pipe(p-n*.138f+u*.244f,p-n*.138f+u*.488f,.032f,chrome);
    }
    for(float h:{.26f,.31f,.525f,.568f})m.ring(p-n*.126f,n,h,h+.014f,.056f,iron,48);
    for(float s:{-1.f,1.f}){
        V pivot=p+axis*(s*.766f);
        m.cyl(pivot,axis,.143f,.115f,enamel,32,.019f);
        m.cyl(pivot+axis*(s*.069f),axis,.097f,.045f,gold,32,.008f);
        m.bolt(pivot+axis*(s*.104f),axis*s,.06f);
    }
    m.cable(p-n*.21f,p-n*.625f-axis*.19f,p+Z*.82f+Y*.57f,p+Z*.837f+Y*.198f,.032f,voidM);
    m.cyl(p-n*.058f,n,.676f,.10f,iron,72,.022f);
    m.ring(p-n*.027f,n,.66f,.717f,.126f,gold,80,0,2*pi,.018f);
    m.cyl(p-n*.003f,n,.66f,.006f,spec,80);
    m.ring(p-n*.115f,n,.39f,.49f,.053f,bronze);
    m.cyl(p-n*.182f,n,.225f,.165f,black);
    m.pipe(p-n*.2f,p+Z*.89f+Y*.23f,.081f,chrome);
    m.box(p+Z*.875f+Y*.16f,{.63f,.54f,.171f},enamel);
    for(float s:{-1.f,1.f})m.cyl(p+axis*(s*.718f),axis,.092f,.082f,iron,24);
    if(g.sink<.97f){
        p=g.winch();
        receiver(m,p,-X,w.path.motor,.75f);
        for(float s:{-1.f,1.f})m.cyl(p+X*.128f-Y*.91f+Z*(s*.262f),Y,.078f,.92f,chrome,16);
    }
    receiver(m,low,-X,w.path.L,.4f);receiver(m,high,upperNormal(),w.path.U,.4f);
    p=lock-Y*.19f;
    for(int j=0;j<=10;j++){
        float a=.15f*j;V u=Y*cosf(a)+X*sinf(a);
        m.block(p+u*.295f,u*.034f,cross(u,Z)*.013f,Z*.204f,bronze);
    }
    for(float s:{-1.f,1.f}){
        m.cyl(p+Z*(s*.29f),Z,.21f,.046f,enamel,36,.012f);
        m.cyl(p+Z*(s*.32f),Z,.105f,.046f,iron);
        m.bolt(p+Z*(s*.352f),Z*s,.078f);
        V c=V{p.x,.294f,p.z+s*.227f};
        m.cyl(c+X*(w.lever*.128f),X,.044f,.55f,chrome);
        m.box(c,{.15f,.135f,.123f},bronze);
        for(float z:{-.128f,0.f,.128f})m.box({p.x-.405f,.145f,p.z+z},{.022f,.091f,.043f},w.latched?ice:amber);
    }
    V dir=heading(0)*sinf(.17f+w.lever*1.3f)+Y*cosf(.17f+w.lever*1.3f);
    for(float s:{-1.f,1.f}){
        V q=p+Z*(.23f*s);
        m.pipe(q,q+dir*.66f,.056f,gold);
        m.bolt(q+Z*(.059f*s),Z*s,.091f);
    }
    m.cyl(p+dir*.66f,Z,.072f,.536f,gold,24,.01f);
    m.cyl(p+dir*.66f,Z,.074f,.296f,w.latched?ice:amber);
}
}
