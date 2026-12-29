#pragma once
#include "feedback.hpp"
// Offline demonstration. No game saves, solves via the usual Play commands.
inline int reel(bool soundOnly=false,bool bonus=false){
    using namespace arc;
    sf::RenderTexture target;
    if(!target.create(1280,720,sf::ContextSettings(24,0,4)))return 10;
    target.setActive(true);
    Play g;HUD ui;GPU gpu;Score score;g.title=true;g.row=1;
    std::ofstream pcm("tour.pcm",std::ios::binary);
    FILE* pipe=soundOnly?nullptr:_popen("ffmpeg.exe -v error -y -f rawvideo -pixel_format rgba -video_size 1280x720 -framerate 30 -i pipe:0 -c:v h264_nvenc -b:v 8M -pix_fmt yuv420p silent.mp4","wb");
    if((!soundOnly&&!pipe)||!pcm)return 11;
    auto ease=[](float t){t=sat(t);return t*t*(3-2*t);};
    int total=bonus?1278:2325;float peak=0;
    int extra=0, remaining=0,shown=-1000;
    for(int i=bonus?0:-510;i<total;i++){
        bool inspecting=false;
        if(bonus){
            if(i==57)g.observatory();
            if(i==299)g.ping();
            if(i==965){g.recordState();g.openBook(4);}
            if(i>=965&&i<1095)g.planetYaw+=.006f;
            if(i==1095&&!g.playRecord()){if(pipe)_pclose(pipe);return 47;}
            if(i==110||i==176)g.swap();
            if(i==347||i==519)g.study();
            if(i==685)g.toggle();
            for(int sub=0;sub<2;sub++){
                float x=i<205?-2.5f:i<545?-4.81f:i<717?-.07f:1.06f;
                float z=i<575?0.f:i<762?-.6f:.6f;
                g.step(1.f/60,0,0,std::clamp((x-g.w.lens.x)*60/.105f,-19.f,19.f),
                    std::clamp((z-g.w.lens.z)*60,-.61f,.61f));
            }
        }else{
        // Insert three read-only interactive views while preserving the original input timing.
        if(shown!=i&& (i==190||i==623||i==1345)){
            shown=i;remaining=i==190?146:209;g.study();
            if(!g.trace.open()){if(pipe)_pclose(pipe);return 46;}
        }
        inspecting=remaining>0;
        if(!inspecting&&g.trace.open())g.study();
        if(!inspecting){
        if(i==-437)g.tutorial();
        if(i==-341||i==-264)g.interact();
        if(i==0&&g.w.room!=1)return 41;
        if(i==138||i==484||i==531||i==607||i==718||i==960||i==1266||i==1330||
           i==1450||i==1610||i==1720||i==1873||i==2100)g.focus();
        if(i==220||i==577||i==1040||i==1353||i==1712||i==1860)g.toggle();
        if(i==338||i==1129)g.faceFront();
        if(i==514||i==1298)g.interact();
        if(i==598)g.level();
        if(i==36||i==627||i==1357||i==1910)g.feedMode=2;
        if(i==128||i==782||i==1495||i==2160)g.feedMode=1;
        if(i==846){g.next();if(g.w.room!=2)return 42;}
        if(i==1552){g.next();if(g.w.room!=3)return 43;}
        if(i==2200)g.ui=false;
        }
        for(int j=0;j<2;j++){
            int f=2*(i-381)+j;
            int frame=2*i+j;
            auto span=[&](int start,int duration){return frame>=2*start&&frame<2*start+duration;};
            bool walk=span(-387,55)||span(-319,67)||(span(-96,132)&&!g.w.room)||(f>=0&&f<197)||span(1160,203);
            float turn=span(-194,47)?-23.f:(span(648,64)||span(1378,51)||span(2008,80))?23.f:
                (span(1059,28)||span(1660,34)||span(1750,67))?-23.f:0.f;
            g.step(1.f/60,walk?1.f:0.f,0,turn);
        }
        if(i==819||i==1529)g.ui=false;
        }
        if(!soundOnly){
        auto cam=g.camera();
        
        if(i>=2200)cam.focal+=.57f*ease((i-2200)/124.f);
        if(!g.chart)gpu.render(target,g.displayed(),cam,g.view.top,(i+510+extra)/30.f);
        ui.paint(target,g,gpu);target.display();
        auto img=target.getTexture().copyToImage();
        if(fwrite(img.getPixelsPtr(),1280*720*4,1,pipe)!=1){_pclose(pipe);return 12;}
        }
        short buf[3200];score.render(g,buf,1600);
        float gain=ease((bonus?i:i+510)/18.f)*ease((total-i)/30.f);
        for(auto& v:buf){v=short(v*gain);peak=std::max(peak,fabsf(float(v)));}
        pcm.write((char*)buf,sizeof buf);
        if(inspecting){--remaining;++extra;--i;}
    }
    int r=pipe?_pclose(pipe):0;pcm.close();
    std::cout<<"Movie encoder "<<r<<", solved "<<g.w.won<<", audio peak "<<peak<<std::endl;
    return r==0&&(bonus?g.w.room==4&&g.w.lens.found:g.w.room==3)&&g.w.won&&peak>100&&pcm.good()?0:13;
}
