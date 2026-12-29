#include "optics.hpp"
#include <iostream>
#include <stdexcept>
using namespace arc;
int checks;
void check(bool c,const char* what){if(!c){std::cerr<<"Failed: "<<what<<"\n";std::exit(1);}++checks;}
void run(World& w,float seconds){for(int i=0;i<int(60*seconds);++i)w.tick(1.f/60);}
int main(){
    check(len(reflect(X,unit(Y-X))-Y)<.0001f,"90 degree turn");
    check(refract(unit({1,-.1f,0}),Y,1.5f).internal,"total internal reflection");
    check(len(refract(-Y,Y,.66f).dir+Y)<.0001f,"normal incidence");
    check(plane({{},X},Y,Y)==farT,"parallel");
    check(boxHit({{},X},{{2,-1,-1},{3,1,1}})==2,"slabs");
    for(int early=0;early<=1;++early){
        World w;
        check(w.path.motor==.5f && w.path.L==0 && w.path.U==0,"initial");
        check(w.path.parts.back().end==Wall,"low mirror blocked");
        for(int i=0;i<240;++i)w.move(X*.05f);
        check(w.player.x< -1.8f,"closed bridge");
        if(early){w.raised=true;w.rig.yaw=17;run(w,2);check(w.path.U>.4f&&w.bridge==0,"pre-align");}
        w.withdrawn=true;run(w,3);
        check(w.bridge==1&&w.path.motor==1 && w.path.L==0,"bridge opens");
        w.latch();check(!w.latched,"remote forbidden");
        for(int i=0;i<38;++i)w.move(X*.05f);
        w.withdrawn=false;run(w,3);check(w.bridge==1 && !w.latched,"safe brake");
        for(int i=0;i<45;++i)w.move(X*.05f);
        w.latch();run(w,2);
        check(w.latched&&w.path.L==.5f && w.path.motor==0,"far lock");
        w.raised=true;w.rig.yaw=16.7f;run(w,6);
        check(w.won&&w.dawn==1 && fabsf(w.path.U-.475f)<.0001f,"dawn");
        check(w.path.U+w.path.L<=1,"energy");
    }
    World w;w.latched=true;w.raised=true;w.rig.yaw=-30;run(w,4);
    check(!w.won&&w.path.U==0,"incorrect aim");
    w.rig.yaw=16.7f;run(w,.95f);w.rig.yaw=0;run(w,.1f);check(!w.won&&w.stable==0,"interrupt");
    Network n;n.prism=-11;auto dual=n.rain();
    check(dual.L>0&&dual.L<.18f,"neutral density below threshold");
    bool tir=false;for(auto s:dual.parts)if(s.end==Total)tir=true;
    check(tir,"internal reflection in physical wedge");
    n.filter=1;check(n.rain().L>.18f&&n.rain().U==0,"red only");
    n.filter=2;n.prism=10;check(n.rain().U>.18f&&n.rain().L==0,"blue only");
    int invalid=0;
    for(int a=-140;a<=160;a++){
        n.prism=a*.1f;n.filter=0;
        auto r=n.rain();float sum=0;
        for(auto s:r.parts){
            if(!std::isfinite(len(s.b-s.a))||len(s.b-s.a)>22)invalid++;
            if(s.end==Entry)sum+=s.energy;
        }
        if(sum>n.white+.0001f||r.parts.size()>20)invalid++;
    }
    check(!invalid,"301 wedge positions bounded and finite");
    World x;x.room=3;x.net.pin=true;x.net.prism=9;x.net.filter=2;x.net.red=21.5f;x.net.blue=-21.5f;
    run(x,3);check(!x.won&&x.path.L>.4f&&x.path.U==0,"simultaneous direct aim cannot bypass shutter");
    x.net.red=-9;run(x,2);check(x.path.motor>.4f&&x.path.U>.2f,"pilot lock");
    x.net.red=21.5f;run(x,.72f);x.net.filter=0;run(x,2);
    check(x.stable==0&&x.net.shutter==0&&!x.won,"remote loss resets lock and timer");
    Afterglow lens;Path rays;
    bool valid=true,snell=true,symmetry=true;
    for(int b=0;b<2;b++)for(int offset=-74;offset<=74;++offset){
        lens.open=true;lens.blue=b!=0;lens.x=-1.2f;lens.z=offset*.01f;lens.cast(rays);
        if(rays.parts.size()!=15){valid=false;continue;}
        for(int i=0;i<5;i++){
            auto& a=rays.parts[3*i];auto& d=rays.parts[3*i+1];auto& c=rays.parts[3*i+2];
            auto sine=[](V n,V u){return len(cross(n,unit(u)));};
            valid&=std::isfinite(lens.spots[i])&&a.end==Entry&&d.end==Exit&&a.b.x<d.b.x&&d.b.x<c.b.x;
            snell&=fabsf(sine(a.n,a.b-a.a)-lens.index()*sine(a.n,d.b-d.a))<.0003f;
            snell&=fabsf(sine(d.n,c.b-c.a)-lens.index()*sine(d.n,d.b-d.a))<.0003f;
            if(offset==0)symmetry&=fabsf(lens.spots[i]+lens.spots[4-i])<.0001f;
        }
    }
    check(valid,"298 positions and bands, ordered lens intersections");
    check(snell,"Snell relation at both caps");
    check(symmetry,"symmetrical beam spread on axis");
    std::cout<<checks<<" checks passed\n";
}
