#pragma once
#include "feedback.hpp"
// Offline demonstration. No game saves, solves via the usual Play commands.
inline int reel(bool soundOnly=false){
    using namespace arc;
    sf::RenderTexture target;
    if(!target.create(1280,720,sf::ContextSettings(24,0,4)))return 10;
    target.setActive(true);
    Play g;HUD ui;GPU gpu;Score score;g.title=true;g.row=1;
    std::ofstream pcm("tour.pcm",std::ios::binary);
    FILE* pipe=soundOnly?nullptr:_popen("ffmpeg.exe -v error -y -f rawvideo -pixel_format rgba -video_size 1280x720 -framerate 30 -i pipe:0 -c:v h264_nvenc -b:v 8M -pix_fmt yuv420p silent.mp4","wb");
    if((!soundOnly&&!pipe)||!pcm)return 11;
    auto ease=[](float t){t=sat(t);return t*t*(3-2*t);};
    int total=2325;float peak=0;
    for(int i=0;i<total;i++){
        if(i==78)g.start(false);
        if(i==138){g.ui=false;g.inspect();}
        if(i==191)g.inspect();
        if(i==248){g.view=View{};g.ui=true;g.swap();}
        if(i==271)g.toggle();
        if(i==368){g.swap();g.view.yaw=0;g.view.pitch=-8;}
        if(i>=480&&i<=508){
            float t=ease((i-480)/28.f);g.view.yaw=-100*t;g.view.pitch=-8-30*t;
        }
        if(i==514)g.interact();
        if(i==562)g.swap();
        if(i==577)g.toggle();
        if(i==598)g.level();
        if(i==618)g.debug=true;
        if(i==846){g.next();if(g.w.room!=2)return 42;}
        if(i==912)g.inspect();
        if(i==988){g.swap();g.debug=true;}
        if(i==1040)g.toggle();
        if(i==1145){g.debug=false;g.faceFront();g.view.pitch=-5;}
        if(i>=1262&&i<1287){
            float t=ease((i-1262)/24.f);g.view.yaw=79*t;g.view.pitch=-5-21*t;
        }
        if(i==1298)g.interact();
        if(i==1338){g.swap();g.debug=true;}
        if(i==1353)g.toggle();
        if(i==1460)g.ui=false;
        if(i==1552){g.next();if(g.w.room!=3)return 43;}
        if(i==1635)g.swap();
        if(i==1738)g.toggle();
        if(i==1810)g.debug=true;
        if(i==1873){g.link();g.toggle();g.toggle();}
        if(i==1940)g.toggle();
        if(i==1979){g.link();g.toggle();}
        if(i==2200)g.ui=false;
        for(int j=0;j<2;j++){
            int f=2*(i-381)+j;
            int frame=2*i+j;
            auto span=[&](int start,int duration){return frame>=2*start&&frame<2*start+duration;};
            bool walk=(f>=0&&f<197)||span(1160,203);
            float turn=(span(648,64)||span(1365,51)||span(2008,80))?23.f:
                (span(1059,28)||span(1660,34)||span(1750,67))?-23.f:0.f;
            g.step(1.f/60,walk?1.f:0.f,0,turn);
        }
        if(i==742)g.ui=false;
        if(!soundOnly){
        auto cam=g.camera();
        if(i>=742&&i<846)cam.focal+=.58f*ease((i-742)/98.f);
        if(i>=2200)cam.focal+=.57f*ease((i-2200)/124.f);
        gpu.render(target,g.displayed(),cam,g.view.top,i/30.f);
        ui.paint(target,g);target.display();
        auto img=target.getTexture().copyToImage();
        if(fwrite(img.getPixelsPtr(),1280*720*4,1,pipe)!=1){_pclose(pipe);return 12;}
        }
        short buf[3200];score.render(g,buf,1600);
        float gain=ease(i/18.f)*ease((total-i)/30.f);
        for(auto& v:buf){v=short(v*gain);peak=std::max(peak,fabsf(float(v)));}
        pcm.write((char*)buf,sizeof buf);
    }
    int r=pipe?_pclose(pipe):0;pcm.close();
    std::cout<<"Movie encoder "<<r<<", solved "<<g.w.won<<", audio peak "<<peak<<std::endl;
    return r==0&&g.w.room==3&&g.w.won&&peak>100&&pcm.good()?0:13;
}
