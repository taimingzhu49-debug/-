#pragma once
#include "optics.hpp"
#include <istream>
#include <ostream>
namespace arc {
// Only optical coordinates are persisted. Rebuild actual rays on every viewing.
struct Alignment {
    float yaw=0,prism=0,red=0,blue=0,up=.475f,x=0,z=0;
    bool capture(const World& w){
        if(!w.won)return false;
        *this={w.rig.yaw,w.net.prism,w.net.red,w.net.blue,w.net.upstream,w.lens.x,w.lens.z};
        return true;
    }
    bool reconstruct(int i,World& world)const{
        if(!(i>=0&&i<5&&fabsf(yaw)<=35&&prism>=-14&&prism<=16&&fabsf(red)<=36&&fabsf(blue)<=36
            &&up>=.4f&&up<=.5f&&x>=-6.25f&&x<=2.2f&&fabsf(z)<=.74f))return false;
        World a;a.room=std::min(i+1,4);
        if(i==0){
            a.latched=a.raised=true;a.rig.yaw=yaw;a.rig.sink=a.rig.lift=a.lever=a.bridge=1;
        }else if(i==1||i==2){
            a.net.prism=prism;a.net.upstream=up;a.net.red=red;a.net.blue=blue;
            a.net.filter=2;a.net.door=1;a.net.shutter=i==2?1.f:0.f;a.net.pin=true;
        }else{
            auto& l=a.lens;l.blue=l.open=true;l.drop=1;l.x=x;l.z=z;l.found=i==4;
        }
        a.tick(0);
        if(i==0?(a.path.L<.4f||a.path.U<.4f):i==1?a.path.U<.18f:i==2?(a.path.L<.36f||a.path.U<.18f):a.lens.hits!=5)return false;
        a.won=true;a.stable=1.25f;a.dawn=1;a.lens.hold=1;world=a;return true;
    }
};
struct Logbook{
    int mask=0;
    std::array<Alignment,5> records{};
    bool pending=false,scanned=false;
    Afterglow lens;
    static int entry(const World& w){return w.room==4?(w.lens.found?4:3):w.room-1;}
    bool has(int i)const{return i>=0&&i<5&&(mask&(1<<i));}
    int count()const{int n=0;for(int i=0;i<5;i++)n+=has(i);return n;}
    void take(const World& w,bool scan){
        if(w.room==4){pending=!w.won;scanned=scan;lens=w.lens;}
        int i=entry(w);if(i>=0&&i<5&&records[i].capture(w))mask|=1<<i;
    }
    void write(std::ostream& out)const{
        out.precision(9);
        out<<"STARCARD1 "<<mask<<" "<<pending<<" "<<lens.open<<" "<<lens.found<<" "
           <<lens.blue<<" "<<lens.x<<" "<<lens.z<<" "<<scanned<<"\n";
        for(const auto& a:records)out<<a.yaw<<" "<<a.prism<<" "<<a.red<<" "<<a.blue<<" "<<a.up<<" "<<a.x<<" "<<a.z<<"\n";
    }
    bool read(std::istream& in){
        Logbook b;std::string tag;auto& l=b.lens;
        if(!(in>>tag>>b.mask>>b.pending>>l.open>>l.found>>l.blue>>l.x>>l.z>>b.scanned)
          ||tag!="STARCARD1"||b.mask<0||b.mask>31||!(l.x>=-6.25f&&l.x<=(l.open?2.2f:-.92f)&&fabsf(l.z)<=.74f)
          ||(!l.open&&(l.z!=0||l.found||b.scanned)))return false;
        for(int i=0;i<5;++i){
            auto& a=b.records[i];World check;
            if(!(in>>a.yaw>>a.prism>>a.red>>a.blue>>a.up>>a.x>>a.z)||(b.has(i)&&!a.reconstruct(i,check)))return false;
        }
        *this=b;return true;
    }
};
}
