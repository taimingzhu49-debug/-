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
    std::cout<<checks<<" checks passed\n";
}
