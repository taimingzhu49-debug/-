#include "play.hpp"
#include "reel.hpp"
SFML_DEFINE_DISCRETE_GPU_PREFERENCE
using namespace arc;
int main(int argc,char**argv)try{
    if(argc==2&&std::string(argv[1])=="--movie")return reel();
    sf::RenderTexture target;
    sf::ContextSettings config(24,0,4);
    if(!target.create(1440,810,config)&&!target.create(1440,810,sf::ContextSettings(24)))return 4;
    target.setActive(true);
    std::cout<<glGetString(GL_RENDERER)<<" / "<<glGetString(GL_VERSION)<<std::endl;
    GPU gpu;World w;View cam;
    auto shot=[&](const char* name,Camera c,bool top=false){
        gpu.render(target,w,c,top,1);
        auto err=glGetError();target.display();
        auto img=target.getTexture().copyToImage();
        if(!img.saveToFile(std::string(name)+".png")||err)throw std::runtime_error("GL or image failure "+std::to_string(err));
        std::cout<<name<<" OK"<<std::endl;
    };
    shot("entry",cam.camera(w));
    shot("open",{{-9.78f,2.47f,-4.47f},{-.2f,2.78f,-1.05f},1.46f});
    shot("mast",{{-2.77f,w.rig.mirror().y-.89f,-1.26f},w.rig.mirror(),1.86f});
    shot("opening",{{-6.76f,2.51f,-4.82f},{-.91f,2.88f,-2.39f},1.4f});
    {Play g;HUD ui;gpu.render(target,w,cam.camera(w),false,0);ui.paint(target,g);target.display();
    target.getTexture().copyToImage().saveToFile("controls.png");}
    cam.top=true;shot("overhead",cam.camera(w),true);
    shot("emitter",{{-6.65f,1.96f,-1.47f},{-8.35f,1.27f,0},1.85f});
    w.withdrawn=true;for(int i=0;i<190;++i)w.tick(1.f/60);
    w.player={2.22f,1.72f,-2.6f};w.latch();w.withdrawn=false;w.raised=true;w.rig.yaw=16.7f;
    for(int i=0;i<420;i++)w.tick(1.f/60);
    if(!w.won)return 2;
    w.player=World{}.player;cam.top=false;shot("dawn",cam.camera(w));
    return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 3;}
