#pragma once
// 独立光学层。X 朝向对岸，Y 朝上，Z 在入口右方。长度单位为米。
#include <algorithm>
#include <cmath>
#include <array>
#include <vector>
namespace arc {
constexpr float pi=3.14159265f, eps=.0005f, farT=1e5f;
inline float rad(float d){return d*(pi/180);}
inline float sat(float x){return std::clamp(x,0.f,1.f);}
struct V {
    float x=0,y=0,z=0;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator-()const{return {-x,-y,-z};}
    V operator*(float a)const{return {x*a,y*a,z*a};}
};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float len(V a){return sqrtf(dot(a,a));}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V unit(V a){return a*(1.f/std::max(len(a),1e-8f));}
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline V heading(float angle){return X*cosf(rad(angle))+Z*sinf(rad(angle));}
inline V reflect(V d,V n){return d-n*(2*dot(d,n));}
struct Bend{V dir; bool internal;};
// 法线朝向入射介质，eta 是入射侧与出射侧折射率之比。
inline Bend refract(V d,V n,float eta){
    const float c=-dot(d,n), k=1-eta*eta*(1-c*c);
    if(k<0)return {reflect(d,n),true};
    return {unit(d*eta+n*(eta*c-sqrtf(k))),false};
}
struct Ray {V o,d; V at(float t)const{return o+d*t;}};
inline float plane(Ray r,V p,V n){
    float a=dot(r.d,n);
    if(fabsf(a)<1e-6f)return farT;
    float t=dot(p-r.o,n)/std::copysign(std::max(fabsf(a),1e-6f),a);
    return t>eps?t:farT;
}
inline float disc(Ray r,V p,V n,float radius){
    float t=plane(r,p,n);
    return t<farT && len(r.at(t)-p)<=radius?t:farT;
}
inline float rect(Ray r,V p,V n,V u,float w,float h){
    float t=plane(r,p,n);V q=r.at(t)-p;
    return fabsf(dot(q,u))<=w && fabsf(dot(q,cross(n,u)))<=h?t:farT;
}
struct Box {V lo,hi;};
inline float boxHit(Ray r,Box b){
    float a=-farT,h=farT;
    auto axis=[&](float o,float d,float l,float u){
        if(fabsf(d)<1e-7f)return o>=l && o<=u;
        float s=(l-o)/d,e=(u-o)/d;
        a=std::max(a,std::min(s,e));h=std::min(h,std::max(s,e));
        return h>=a;
    };
    if(!axis(r.o.x,r.d.x,b.lo.x,b.hi.x)||!axis(r.o.y,r.d.y,b.lo.y,b.hi.y)||
       !axis(r.o.z,r.d.z,b.lo.z,b.hi.z)||h<=eps)return farT;
    return a>eps?a:h;
}
enum Hit {Hull,Wall,Split,Mirror,Winch,Low,High,Entry,Exit,Total,RedPort,BluePort,Valve,Collector,Polarizer,FocusPort,EchoPort,Screen};
struct Segment {V a,b,n; Hit end;float energy;int band=0;float brightness=1,pulse=-1; /* display only */};
constexpr V source{-7.65f,1.4f,0},low{5,1.4f,0},high{5,5.2f,3},lock{2.28f,.98f,-3.52f};
constexpr float lane=-2.6f;
inline V upperNormal(){return unit(V{-10,0,-3});}
// 遮光架实体与两个方孔共享一组尺寸。渲染和求交都遍历这张表。
constexpr std::array<Box,7> gate={{
    {{-.10f,0,-.68f},{.1f,1.05f,.68f}},
    {{-.10f,1.05f,-.68f},{.1f,1.75f,-.35f}},
    {{-.10f,1.05f,.35f},{.1f,1.75f,.68f}},
    {{-.10f,1.75f,-.68f},{.1f,2.06f,.68f}},
    {{-.10f,2.82f,-.90f},{.1f,4.8f,3.32f}},
    {{-.10f,4.8f,-.90f},{.1f,5.6f,1.1f}},
    {{-.10f,4.8f,1.9f},{.1f,5.6f,3.32f}}
}};
constexpr Box lintel{{-.10f,5.6f,-.90f},{.1f,5.9f,3.32f}};
struct Path{
    std::vector<Segment> parts;
    float motor=0,L=0,U=0;
};
struct Rig{
    float slide=0,lift=0,yaw=-8,sink=0;
    V plate()const{return {-5,1.4f,slide*1.13f};}
    V mirror()const{return {-5,3.2f+lift*2,0};}
    V mirrorN()const{return unit(heading(yaw)-Y);}
    V winch()const{return {-2,1.4f-sink*2.25f,0};}
    void cast(Ray r,float energy,int depth,Path& result)const{
        if(depth>=16||energy<.01f||result.parts.size()>=128)return;
        float best=boxHit(r,{{-10.5f,-9,-7},{8.34f,10,7}});
        Hit hit=Hull;V n{};
        auto test=[&](float t,Hit kind,V normal){
            if(t<best){best=t;hit=kind;n=normal;}
        };
        for(auto b:gate)test(boxHit(r,b),Wall,-X);
        test(boxHit(r,lintel),Wall,-X);
        V splitter=unit(Y-X);
        test(rect(r,plate(),splitter,Z,.39f,.53f),Split,splitter);
        test(disc(r,mirror(),mirrorN(),.66f),Mirror,mirrorN());
        test(disc(r,winch(),-X,.58f),Winch,-X);
        test(disc(r,low,-X,.50f),Low,-X);
        test(disc(r,high,upperNormal(),.50f),High,upperNormal());
        if(best>=farT)return;
        V q=r.at(best);result.parts.push_back({r.o,q,n,hit,energy});
        if(hit==Split){
            cast({q,r.d},energy*.5f,depth+1,result);
            cast({q,reflect(r.d,n)},energy*.5f,depth+1,result);
        }else if(hit==Mirror)cast({q,reflect(r.d,n)},energy*.95f,depth+1,result);
        else if(dot(r.d,n)<0){
            if(hit==Winch)result.motor+=energy;
            if(hit==Low)result.L+=energy;
            if(hit==High)result.U+=energy;
        }
    }
    Path solve()const{Path p;p.parts.reserve(8);cast({source,X},1,0,p);return p;}
};
inline float towards(float a,float b,float step){return a+std::clamp(b-a,-step,step);}
#include "relay.inl"
constexpr V wakePanel{-6.2f,1.25f,-1.12f},wakePivot{-2,1.68f,1.55f},
    wakeSource{-2,1.68f,4.95f},wakeGoal{5.05f,1.68f,-2.15f};
inline float horizontal(V a,V b){return hypotf(a.x-b.x,a.z-b.z);}
#include "afterglow.inl"
struct World {
    Afterglow lens;
    V wakeNormal()const{return heading(45.f+rig.yaw);}
    void wakeTick(float dt){
        path.parts.clear();path.U=path.L=path.motor=0;
        if(!lever)return;
        const V n=wakeNormal();
        Ray light{wakeSource,-Z};
        float hit=disc(light,wakePivot,n,.70f);
        if(hit>=farT)return;
        const V p=light.at(hit);
        path.parts.push_back({light.o,p,n,Mirror,1});
        Ray beam{p,unit(reflect(light.d,n))};
        const float target=disc(beam,wakeGoal,-X,.54f);
        float stop=boxHit(beam,{{-10,0,-6},{5.24f,9,6}});
        // The door slides behind the sensor. The open aperture leads into the airlock.
        if(bridge*3.68f>p.y&&fabsf(beam.at(stop).z)<1.14f)stop=plane(beam,{8,0,0},X);
        const bool live=target<stop;
        path.parts.push_back({p,beam.at(live?target:stop),-X,live?High:Wall,.95f});
        if(live)path.U=.95f;
        stable=live?stable+dt:0;
        if(stable>=.85f)latched=true;
        bridge=towards(bridge,latched?1.f:0.f,dt*.82f);
        dawn=bridge;
    }
    int room=1;
    Network net;
    Rig rig;Path path=rig.solve();
    V player{-9.52f,1.72f,-2.82f};
    bool withdrawn=false,raised=false,latched=false,won=false;
    float charge=0,bridge=0,lever=0,stable=0,dawn=0;
    bool nearLock()const{return player.x>=1.7f && len(player-lock)<2.1f;}
    void latch(){if(!latched&&nearLock()&&bridge>=1)latched=true;}
    void move(V delta){
        auto valid=[&](V p){
            if(p.x< -9.8f || p.x>7.55f||fabsf(p.z)>5.31f)return false;
            if(room==4)return (fabsf(p.z)>2.68f||p.x< -9.15f||p.x>6.85f)&&fabsf(p.z)<5.1f;
            if(room==0)return fabsf(p.z)<4.22f && (p.x<4.36f||(bridge>=1&&fabsf(p.z)<.86f))
                &&horizontal(p,wakePanel)>.66f&&horizontal(p,wakePivot)>.92f&&horizontal(p,wakeSource)>1;
            if(room>1)return net.clear(p,room);
            if(fabsf(p.x)<1.83f && (bridge<1||fabsf(p.z-lane)>.71f))return false;
            auto closeTo=[&](V a,float d){return len(V{a.x-p.x,0,a.z-p.z})<d;};
            if(closeTo({-8.22f,0,0},1.04f)||closeTo(low,1)||closeTo(high,.88f)||closeTo(lock,.60f)||
              closeTo({-2,0,0},.9f))return false;
            if(fabsf(p.x+5)<.99f && p.z>-.95f && p.z<2.05f)return false;
            return true;
        };
        V q=player+X*delta.x;if(valid(q))player=q;
        q=player+Z*delta.z;if(valid(q))player=q;
    }
    void tick(float dt){
        if(room==4){lens.update(path,dt,won,dawn);return;}
        if(room==0){wakeTick(dt);return;}
        if(room>1){
            if(!won){
                path=net.solve(room,dt,player);
                bool live=room==2?net.pin&&path.U>=.18f:path.L>=.36f&&path.U>=.18f;
                stable=live?stable+dt:0;won=stable>=1.25f;
            }
            if(won)dawn=sat(dawn+dt*.29f);
            return;
        }
        rig.slide=towards(rig.slide,withdrawn?1.f:0.f,dt*1.95f);
        rig.lift=towards(rig.lift,raised?1.f:0.f,dt*.81f);
        lever=towards(lever,latched?1.f:0.f,dt*2);
        rig.sink=towards(rig.sink,lever>=1?1.f:0.f,dt*1.28f);
        path=rig.solve();
        charge=path.motor>=.75f?std::min(.6f,charge+dt):0;
        // 桥上及对岸安全制动只保证通行，不会自动释放光路。
        const bool brake=bridge>=1 && player.x>=-1.85f;
        bridge=towards(bridge,(latched||brake||charge>=.6f)?1.f:0.f,dt*.68f);
        if(!won){
            stable=latched&&path.L>=.4f&&path.U>=.4f?stable+dt:0;
            won=stable>=1.2f;
        }
        if(won)dawn=sat(dawn+dt*.34f);
    }
};
}
