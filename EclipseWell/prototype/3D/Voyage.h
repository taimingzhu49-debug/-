#pragma once
#include "Room.h"
#include <filesystem>

namespace room3d {
namespace optics {
float hitRectangle(Vec3,Vec3,const Quad&,Vec3);
float hitBox(Vec3,Vec3,Box,bool exitOnly=false);
}

struct Voyage {
    static constexpr Box baffle{{11.86f,0,-.45f},{12.16f,3.36f,2.02f}};
    static constexpr float lane=3.15f;
    static constexpr int first(int k) {return k==0?0:k==1?1:3;}
    static constexpr int count(int k) {return k==0?1:2;}
    static constexpr float center(int k) {return (k-1)*12.f;}
    static constexpr int target(int i) {return i<3?i:3;}
    static constexpr int sector(float x) {return x<-6?0:x<6?1:2;}
    static constexpr int owner(int i) {return i==0?0:i<3?1:2;}
    static constexpr std::array<Vec3,3> source{{{-16.52f,1.45f,1.52f},{-4.52f,2.25f,-1.75f},{7.48f,1.55f,1.05f}}};
    std::array<Mirror,5> mirrors{{
        {{-11.4f,1.45f,1.52f},38,0},{{-1.7f,2.25f,-1.75f},-42,0},{{2.45f,2.25f,-1.75f},-70,0},
        {{10,1.55f,1.05f},42,0},{{13.3f,2.8f,-2.1f},-40,0}
    }};
    std::array<Receiver,4> rx{{
        {{-6.38f,2.25f,-1.75f},{}},{{1.65f,1.4f,1.25f},{}},
        {{5.62f,1.55f,1.05f},{}},{{16.65f,2.2f,.55f},{}}
    }};
    std::vector<Segment> rays;
    std::array<float,2> charge{}, door{};
    std::array<bool,2> unlocked{};
    Vec3 player{-16.7f,1.68f,lane};
    float yaw=0,pitch=-5, orbit=96, elevation=41, radius=15.3f;
    int zone=0, selected=0, visited=0;
    static constexpr Vec3 pad{16.18f,0,lane};
    float transmit=0;
    bool charged() const {return stable>=.85f;}
    bool onPad() const {
        const float a=player.x-pad.x,b=player.z-pad.z;
        return a*a+b*b<.83f*.83f;
    }
    float elapsed=0, stable=0;
    bool overhead=false,hints=false,assisted=false,done=false;
    Voyage();
    int location() const {return sector(player.x);}
    bool powered(int k) const {return !k || (k==1?rx[0].lit:rx[1].lit && rx[2].lit);}
    bool solved(int k) const {return k==2?rx[3].lit:powered(k+1);}
    bool reached(int k) const {return k>=0 && k<=visited;}
    Mirror aim(int i) const;
    void calibrate(int i);
    void turn(float dx,float dy);
    void choose(int k);
    void swapView();
    void move(float forward,float right,float dt);
    bool clear(Vec3 pos) const;
    void update(float dt);
    void resetZone();
    void save(const std::filesystem::path& path) const;
    void load(const std::filesystem::path& path);
private:
    void trace(int k,Vec3 pos,Vec3 direction,int next,int dest);
};
}
