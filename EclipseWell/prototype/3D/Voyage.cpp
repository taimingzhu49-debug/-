#include "Voyage.h"
#include <algorithm>
#include <fstream>
#include <iomanip>

namespace room3d {
Voyage::Voyage() {
    for(int i=0;i<4;++i) rx[i].normal=unit(mirrors[i==3?4:i].center-rx[i].center);
    update(0);
}

Mirror Voyage::aim(int i) const {
    const Vec3 p=mirrors[i].center;
    const auto from=i==4?mirrors[3].center:source[owner(i)];
    const auto to=i==3?mirrors[4].center:rx[target(i)].center;
    Vec3 n=unit(unit(p-from)-unit(to-p));
    if(dot(n,mirrors[i].normal())<0) n=n*-1;
    return {p,degrees(std::atan2(n.z,n.x)),degrees(std::asin(std::clamp(n.y,-1.f,1.f)))};
}

void Voyage::calibrate(int i) {
    if(done || !hints || !reached(owner(i))) return;
    mirrors[i]=aim(i);
    assisted=true;
    if(i==1 || i==3) selected=i+1;
    update(0);
}

void Voyage::turn(float dx,float dy) {
    if(done) return;
    auto& m=mirrors[selected];
    m.yaw=std::remainder(m.yaw+dx,360.f);
    m.pitch=std::clamp(m.pitch+dy,-80.f,80.f);
}

void Voyage::choose(int k) {
    if(k<0 || k>2 || !reached(k)) return;
    if(zone!=k) selected=first(k);
    zone=k;
    orbit=96;
    elevation=41;
    radius=15.3f;
}

void Voyage::swapView() {
    overhead=!overhead;
    choose(location());
}

void Voyage::resetZone() {
    if(done) return;
    const Voyage initial;
    for(int i=first(zone);i<first(zone)+count(zone);++i) mirrors[i]=initial.mirrors[i];
    selected=first(zone);
    update(0);
}

// Each bulkhead contains a receiver and a powered repeater on the other side.
// A raw hit is insufficient: the path must pass the correct optics in order.
void Voyage::trace(int k,Vec3 pos,Vec3 dir,int next,int dest) {
    const float mid=center(k);
    const Box hull{{mid-6,0,-4.6f},{mid+6,5,4.6f}};
    const Band color=k==0?Band::Warm:k==1?Band::Cool:Band::White;
    for(int step=0;step<9;++step) {
        float d=optics::hitBox(pos,dir,hull,true);
        Surface surface=Surface::Room;
        int id=-1;
        auto hit=[&](float t,Surface what,int index) {
            if(t<d) {d=t;surface=what;id=index;}
        };
        if(k==2) hit(optics::hitBox(pos,dir,baffle),Surface::Wall,-1);
        for(int i=first(k);i<first(k)+count(k);++i)
            hit(optics::hitRectangle(pos,dir,mirrors[i].corners(),mirrors[i].normal()),Surface::Mirror,i);
        for(int i=0;i<4;++i) if(sector(rx[i].center.x)==k)
            hit(optics::hitRectangle(pos,dir,rx[i].corners(),rx[i].normal),Surface::Receiver,i);
        if(!std::isfinite(d)) return;
        pos=pos+dir*d;
        rays.push_back({pos-dir*d,pos,surface,id,k,color});
        if(surface==Surface::Receiver && next==-1 && id==dest && dot(dir,rx[id].normal)<0)
            rx[id].lit=true;
        if(surface!=Surface::Mirror) return;
        if(id!=next) next=-2;
        else {
            if(id==1) trace(k,pos,dir,2,2);
            next=id==3?4:-1;
        }
        const Vec3 n=mirrors[id].normal();
        dir=unit(dir-n*(2*dot(dir,n)));
    }
}

void Voyage::update(float dt) {
    if(!done) elapsed+=dt;
    rays.clear();
    for(auto& r:rx) r.lit=false;
    for(int k=0;k<3;++k) {
        if(!powered(k)) break;
        trace(k,source[k],{1,0,0},first(k),k==2?3:k);
    }
    for(int k=0;k<2;++k) {
        charge[k]=solved(k)?std::min(1.f,charge[k]+dt/.6f):0;
        if(!unlocked[k] && charge[k]>=1) unlocked[k]=true;
        if(unlocked[k]) door[k]=std::min(1.f,door[k]+dt*1.45f);
    }
    if(!done) {
        stable=solved(2) && unlocked[1]?stable+dt:0;
        transmit=charged() && !overhead && onPad()?transmit+dt:0;
        done=transmit>=.65f;
    }
}

bool Voyage::clear(Vec3 p) const {
    if(p.x<-17.58f || p.x>17.58f || std::abs(p.z)>4.08f) return false;
    for(int i=0;i<2;++i) {
        if(std::abs(p.x-(-6+12*i))<.52f && std::abs(p.z-lane)+.32f>=door[i]*1.03f) return false;
    }
    if(p.x>baffle.min.x-.27f && p.x<baffle.max.x+.27f &&
       p.z>baffle.min.z-.27f && p.z<baffle.max.z+.27f) return false;
    auto near=[p](Vec3 a,float r) {float x=p.x-a.x,z=p.z-a.z;return x*x+z*z<r*r;};
    for(const auto& m:mirrors) if(near(m.center,1.29f)) return false;
    for(const auto& r:rx) if(near(r.center,.79f)) return false;
    for(auto s:source) if(near(s+Vec3{-.65f,0,0},1.01f)) return false;
    return true;
}

void Voyage::move(float along,float across,float dt) {
    if(overhead || done) return;
    float a=radians(yaw);
    const float stride=3.7f*std::min(dt,.1f)/std::max(1.f,std::sqrt(along*along+across*across));
    Vec3 x{(along*std::cos(a)-across*std::sin(a))*stride,0,0};
    Vec3 z{0,0,(along*std::sin(a)+across*std::cos(a))*stride};
    if(clear(player+x)) player=player+x;
    if(clear(player+z)) player=player+z;
    visited=std::max(visited,location());
    if(location()!=zone) choose(location());
}

void Voyage::save(const std::filesystem::path& file) const {
    if(file.empty()) return;
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(),ec);
    auto tmp=file; tmp+=".tmp";
    std::ofstream out(tmp);
    out<<std::setprecision(9)<<"LR2 "<<visited<<' '<<player.x<<' '<<player.z<<' '<<yaw<<' '<<pitch<<' '
       <<unlocked[0]<<' '<<unlocked[1]<<' '<<elapsed<<' '<<assisted<<' '<<done<<'\n';
    for(const auto& m:mirrors) out<<m.yaw<<' '<<m.pitch<<'\n';
    out.close();
    if(out) std::filesystem::rename(tmp,file,ec);
}

void Voyage::load(const std::filesystem::path& file) {
    std::ifstream in(file);
    Voyage v;
    std::string id;
    if(!(in>>id>>v.visited>>v.player.x>>v.player.z>>v.yaw>>v.pitch>>v.unlocked[0]>>v.unlocked[1]
         >>v.elapsed>>v.assisted>>v.done) || id!="LR2" || v.visited<0 || v.visited>2 || (v.visited && !v.unlocked[v.visited-1]) || (v.unlocked[1] && !v.unlocked[0])) return;
    for(auto& m:v.mirrors)
        if(!(in>>m.yaw>>m.pitch) || !(std::abs(m.yaw)<=180 && std::abs(m.pitch)<=85)) return;
    for(int i=0;i<2;++i) v.door[i]=v.unlocked[i]?1.f:0.f;
    if(!(std::abs(v.player.x)<18 && std::abs(v.player.z)<4.6f && v.elapsed>=0 && v.elapsed<1.e7f &&
        std::abs(v.yaw)<=180 && std::abs(v.pitch)<=80) || !v.clear(v.player) || !v.reached(v.location())) return;
    v.choose(v.location());
    v.update(0);
    v.done=v.done && v.solved(2) && v.unlocked[1] && v.onPad();
    if(v.done) v.stable=v.transmit=1;
    *this=v;
}
}
