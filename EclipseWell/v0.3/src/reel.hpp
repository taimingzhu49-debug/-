#pragma once
#include "feedback.hpp"
// Offline demonstration. No game saves, solves via the usual Play commands.
inline int reel(){
    using namespace arc;
    sf::RenderTexture target;
    if(!target.create(1280,720,sf::ContextSettings(24,0,4)))return 10;
    target.setActive(true);
    Play g;HUD ui;GPU gpu;Score score;g.title=true;
    std::ofstream pcm("tour.pcm",std::ios::binary);
    FILE* pipe=_popen("ffmpeg.exe -v error -y -f rawvideo -pixel_format rgba -video_size 1280x720 -framerate 30 -i pipe:0 -c:v h264_nvenc -b:v 8M -pix_fmt yuv420p silent.mp4","wb");
    if(!pipe||!pcm)return 11;
    auto ease=[](float t){t=sat(t);return t*t*(3-2*t);};
    int total=840;float peak=0;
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
        for(int j=0;j<2;j++){
            int f=2*(i-381)+j;
            g.step(1.f/60,(f>=0&&f<197)?1.f:0.f,0,(i>=648&&i<680)?23.f:0.f);
        }
        if(i==742)g.ui=false;
        auto cam=g.camera();
        if(i>=742)cam.focal+=.58f*ease((i-742)/98.f);
        gpu.render(target,g.w,cam,g.view.top,i/30.f);
        ui.paint(target,g);target.display();
        auto img=target.getTexture().copyToImage();
        if(fwrite(img.getPixelsPtr(),1280*720*4,1,pipe)!=1){_pclose(pipe);return 12;}
        short buf[3200];score.render(g,buf,1600);
        float gain=ease(i/18.f)*ease((total-i)/30.f);
        for(auto& v:buf){v=short(v*gain);peak=std::max(peak,fabsf(float(v)));}
        pcm.write((char*)buf,sizeof buf);
    }
    int r=_pclose(pipe);pcm.close();
    std::cout<<"Movie encoder "<<r<<", solved "<<g.w.won<<", audio peak "<<peak<<std::endl;
    return r==0&&g.w.won&&peak>100&&pcm.good()?0:13;
}
