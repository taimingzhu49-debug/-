#pragma once
#include "play.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <filesystem>
#include <fstream>
#include <cstdlib>
namespace arc{
struct Checkpoint{
    std::filesystem::path file;
    Checkpoint(){
        wchar_t base[32768];DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",base,32768);
        if(n&&n<32768)file=std::filesystem::path(base)/L"LongNightStation"/L"campaign.dat";
    }
    void options(Play&g,bool write)const{
        if(file.empty())return;
        auto f=file.parent_path()/L"settings.dat";
        if(write){
            std::error_code ec;std::filesystem::create_directories(f.parent_path(),ec);
            std::ofstream(f)<<g.volume<<" "<<g.sensitivity<<" "<<g.mute<<" "<<g.rich<<" "<<g.cinema;
        }else{
            int v,s;bool m,r,c;
            if(std::ifstream(f)>>v>>s>>m>>r>>c){g.volume=std::clamp(v,0,10);g.sensitivity=std::clamp(s,1,10);g.mute=m;g.rich=r;g.cinema=c;}
        }
    }
    Memory read()const{
        std::string magic;std::ifstream in(file);Memory m;
        auto& n=m.net;
        if(!(in>>magic>>m.room>>m.stage>>m.unlocked>>m.filter>>m.raised>>m.yaw
            >>n.prism>>n.filter>>n.pin>>n.red>>n.blue>>n.shutter>>n.upstream>>n.white)||
            magic!="NIGHT1"||m.stage<0||m.stage>3||m.room<1||m.room>3||m.unlocked<m.room||m.unlocked>3||
            !(fabsf(m.yaw)<=35&&n.prism>=-14&&n.prism<=16&&n.filter>=0&&n.filter<=2&&
            fabsf(n.red)<=36&&fabsf(n.blue)<=36&&n.shutter>=0&&n.shutter<=1&&n.upstream>=.4f&&n.upstream<=.5f&&n.white==.5f)
            ||(m.room==3&&!n.pin))return {};
        return m;
    }
    bool write(Memory m)const{
        if(file.empty())return false;
        std::error_code ec;std::filesystem::create_directories(file.parent_path(),ec);if(ec)return false;
        auto t=file;t+=L".tmp";
        std::ofstream out(t);out.precision(9);auto& n=m.net;
        out<<"NIGHT1 "<<m.room<<" "<<m.stage<<" "<<std::max(m.unlocked,m.room)<<" "<<m.filter<<" "<<m.raised<<" "<<m.yaw
           <<" "<<n.prism<<" "<<n.filter<<" "<<n.pin<<" "<<n.red<<" "<<n.blue<<" "<<n.shutter<<" "<<n.upstream<<" "<<n.white<<"\n";out.close();
        return out.good()&&MoveFileExW(t.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
};
// Real time and offline capture use the same 48 kHz stereo generator.
struct Score{
    static constexpr int hz=48000;
    unsigned sample=0;float noise=0,pan=0,motor=0,amp=0,impact=0,bell=0,bright=0,tone=330,foot=0;
    float motion=0,yaw=-8,bridge=0,dist=0;V old=World{}.player;
    int phase=-1;unsigned seed=56731;bool start=false;
    static float wave(float cycles){return sinf(2*pi*cycles);}
    void render(const Play& g,short*out,int count){
        const auto&a=g.w;const auto&r=a.rig;
        bool lift=fabsf(r.lift-float(a.raised))>.003f||fabsf(yaw-r.yaw)>.01f;
        bool slide=fabsf(r.slide-float(a.withdrawn))>.003f;
        bool moving=bridge!=a.bridge||a.lever>0&&r.sink<1;
        float action=a.net.red+a.net.blue+a.net.prism+a.net.shutter*25+a.net.door*25+a.net.filter;
        bool run=lift||slide||moving||motion!=action;motion=action;
        V point=lift?r.mirror():slide?r.plate():moving?V{0,0,lane}:source;
        if(a.room>1)point=a.room==2?prismOrigin:Network::pivot(g.chosen);
        auto cam=g.camera();float side=dot(cam.r,unit(point-cam.eye))*.64f;
        if(phase!=g.phase()||start!=g.title){
            tone=g.w.won?587.33f:g.phase()==4?440.f:g.phase()>=2?293.66f:220.f;
            bell=g.title?.04f:.18f;phase=g.phase();start=g.title;
        }
        if(int(a.bridge*6)!=int(bridge*6)||a.lever>0&&a.lever<.06f)impact=.33f;
        yaw=r.yaw;bridge=a.bridge;
        float stride=len(a.player-old);old=a.player;
        if(stride<.65f)dist+=stride;
        if(dist>.92f){dist=0;foot=.18f;}
        for(int i=0;i<count;i++){
            float t=float(sample++)/hz;
            seed=1664525*seed+1013904223u;
            float hiss=float(seed>>8)/8388608.f-1;noise+=.076f*(hiss-noise);
            amp+=((g.mute?0.f:(g.pause?.16f:1.f)*g.volume/8.f)-amp)*.0018f;
            pan+=(side-pan)*.001f;motor+=((run?.097f:0.f)-motor)*.00071f;
            bright+=(a.dawn-bright)*.00016f;
            float mecha=motor*(wave(93*t+.09f*wave(6*t))+.44f*wave(281*t)+noise*1.7f)+
                 impact*(wave(64*t)+noise*3)+foot*(wave(87*t)+noise*2);
            impact*=.99923f;foot*=.99912f;bell*=.999934f;
            float chime=bell*(wave(tone*t)+.40f*wave(2.001f*tone*t)+.2f*wave(3*tone*t));
            float air=.035f*noise+.046f*wave(55*t)+.033f*wave(82.41f*t)+.022f*wave(110.3f*t)+
                (.017f+.014f*wave(t*.105f))*wave(164.81f*t)+.012f*wave(220*t+.08f*wave(.32f*t));
            float airTone=a.room==2?.032f*wave(329.63f*t+.41f*wave(.21f*t))+.064f*noise:a.room==3?.039f*wave(98*t)+.024f*wave(196.13f*t):0.f;
            float chord=airTone+bright*(.043f*wave(293.66f*t)+.03f*wave(369.99f*t)+.023f*wave(440.f*t));
            for(int k:{-1,1}){
                float pad=.026f*wave((146.83f+k*.16f)*t)+.012f*wave((246.94f+k*.1f)*t);
                float v=amp*(pad+air+chime+chord+mecha*(1+k*pan));
                *out++=short(28000*std::clamp(v,-1.f,1.f));
            }
            if(sample>=hz*128)sample=0;
        }
    }
};
struct Feedback{
    static constexpr int block=1024;
    HWAVEOUT h=nullptr;
    struct Slot{WAVEHDR hdr{};short data[block*2]{};};
    std::array<Slot,6> slots{};
    Score score;unsigned next=0;
    Feedback(){
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,Score::hz,Score::hz*4,4,16,0};
        if(waveOutOpen(&h,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){h=nullptr;return;}
        for(auto& slot:slots){
            auto& a=slot.hdr;a.lpData=(char*)slot.data;a.dwBufferLength=sizeof(slot.data);
            waveOutPrepareHeader(h,&a,sizeof a);
        }
    }
    void pump(const Play&g){
        if(!h)return;
        for(unsigned j=0;j<slots.size();j++){
            auto& slot=slots[next];auto&a=slot.hdr;
            if((a.dwFlags&WHDR_INQUEUE)||!(a.dwFlags&WHDR_PREPARED))break;
            score.render(g,slot.data,block);
            if(waveOutWrite(h,&a,sizeof a)!=MMSYSERR_NOERROR)break;
            next=(next+1)%slots.size();
        }
    }
    ~Feedback(){if(h){
        waveOutReset(h);for(auto& slot:slots)waveOutUnprepareHeader(h,&slot.hdr,sizeof(WAVEHDR));
        waveOutClose(h);
    }}
};
}
