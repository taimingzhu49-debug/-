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
        if(n&&n<32768)file=std::filesystem::path(base)/L"LongNightStation"/L"campaign18.dat";
    }
    bool loadBook(Logbook& result)const{
        if(file.empty())return false;
        auto f=file.parent_path()/L"orbit18.dat";std::error_code ec;
        if(!std::filesystem::exists(f,ec)&&!ec)f=file.parent_path()/L"orbit17.dat";
        if(!std::filesystem::exists(f,ec)&&!ec)f=file.parent_path()/L"orbit16.dat";
        if(!std::filesystem::exists(f,ec))return !ec;
        std::ifstream in(f);return result.read(in);
    }
    bool storeBook(const Logbook& data)const{
        if(file.empty())return false;
        auto f=file.parent_path()/L"orbit18.dat";auto tmp=f;tmp+=L".tmp";
        std::error_code ec;std::filesystem::create_directories(f.parent_path(),ec);if(ec)return false;
        std::ofstream out(tmp);data.write(out);out.close();
        return out.good()&&MoveFileExW(tmp.c_str(),f.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
    void options(Play&g,bool write)const{
        if(file.empty())return;
        auto f=file.parent_path()/L"settings.dat";
        if(write){
            std::error_code ec;std::filesystem::create_directories(f.parent_path(),ec);
            std::ofstream(f)<<g.volume<<" "<<g.sensitivity<<" "<<g.mute<<" "<<g.rich<<" "<<g.cinema<<" "<<g.music<<" "<<g.stepsLevel<<" "<<g.effects;
        }else{
            int v,s;bool m,r,c;
            std::ifstream in(f);if(in>>v>>s>>m>>r>>c){g.volume=std::clamp(v,0,10);g.sensitivity=std::clamp(s,1,10);g.mute=m;g.rich=r;g.cinema=c;
                int a,b,d;
                if(in>>a>>b>>d){g.music=std::clamp(a,0,10);g.stepsLevel=std::clamp(b,0,10);g.effects=std::clamp(d,0,10);}
            }
        }
    }
    Memory read()const{
        std::error_code ec;auto f=file;
        if(f.filename()==L"campaign18.dat"&&!std::filesystem::exists(f,ec)&&!ec)f=f.parent_path()/L"campaign17.dat";
        if(f.filename()==L"campaign17.dat"&&!std::filesystem::exists(f,ec)&&!ec)f=f.parent_path()/L"campaign16.dat";
        if(f.filename()==L"campaign16.dat"&&!std::filesystem::exists(f,ec)&&!ec)f=f.parent_path()/L"campaign15.dat";
        std::string magic;std::ifstream in(f);Memory m;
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
}
#include "sound.hpp"
namespace arc {
struct Feedback{
    static constexpr int block=512;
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
