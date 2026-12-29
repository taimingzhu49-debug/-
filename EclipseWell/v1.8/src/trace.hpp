#pragma once
#include "render.hpp"
#include <string>
namespace arc {
// A read-only path viewer. Reconstruct independent routes from the cast segments,
// so a branch never appears to jump from the previous branch's endpoint.
struct Trace {
    struct Route {std::vector<int> steps; int band=0;};
    Path snapshot;
    std::vector<Route> routes;
    int selected=0, cursor=0, room=0;
    float clock=0,age=0;
    bool playing=false;
    bool open()const{return !routes.empty();}
    const Route& route()const{return routes[selected];}
    int count()const{return int(route().steps.size());}
    const Segment& at(int i)const{return snapshot.parts[route().steps[i]];}
    const Segment& current()const{return at(cursor);}
    float travel()const{return std::clamp(.22f*len(current().b-current().a),.51f,1.55f);}
    float amount()const{return sat(clock/travel());}
    bool done()const{return cursor==count()-1&&amount()>=1;}
    void begin(const World& scene,int band){
        *this=Trace{};room=scene.room;snapshot=scene.path;
        auto& parts=snapshot.parts;
        const int n=int(parts.size());
        std::vector<int> parent(n,-1),children(n);
        for(int i=0;i<n;++i){
            for(int j=i-1;j>=0;--j){
                if(parts[j].band&&parts[j].band!=parts[i].band)continue;
                if(len(parts[j].b-parts[i].a)>eps)continue;
                parent[i]=j;children[j]++;break;
            }
        }
        for(int i=0;i<n;++i)if(!children[i]){
            Route r; r.band=parts[i].band;
            for(int j=i;j>=0;j=parent[j])r.steps.push_back(j);
            std::reverse(r.steps.begin(),r.steps.end());
            if((band&&band==r.band)||(room==1&&scene.latched&&r.steps.size()>2))selected=int(routes.size());
            routes.push_back(r);
        }
        playing=open();
    }
    void branch(){selected=(selected+1)%int(routes.size());cursor=0;clock=0;playing=true;}
    void seek(int i){cursor=std::clamp(i,0,count()-1);clock=travel();playing=false;}
    void play(){
        if(done()){cursor=0;clock=0;playing=true;return;}
        playing=!playing;
    }
    void advance(float dt){
        age+=dt;
        if(!playing)return;
        clock+=dt;
        if(done()){playing=false;return;}
        if(clock>=travel()+1.35f){cursor++;clock=0;}
    }
    void illuminate(World& scene)const{
        scene.path=snapshot;
        for(auto& p:scene.path.parts)p.brightness=.12f;
        for(int i=0;i<count();++i){
            auto& p=scene.path.parts[route().steps[i]];
            p.brightness=i<cursor?.92f:i==cursor?1.25f:.30f;
            if(i==cursor)p.pulse=amount();
        }
    }
    Camera camera(float aspect)const{
        V center=room==4?V{-1.5f,2,0}:room==1?V{-1.45f,2.7f,.35f}:room==2?V{-.86f,1.9f,.14f}:room==3?V{-.32f,1.7f,0}:V{.2f,1.5f,1.18f};
        V offset=room==4?V{0,12,6}:room==1?V{-3.85f,11.15f,11.85f}:room==2?V{-.18f,13.45f,6.65f}:room==3?V{-.85f,14.72f,6.77f}:V{-.55f,10.45f,6.52f};
        float focal=room==4?2.29f:room==1?1.93f:room==2?1.97f:room==3?1.68f:1.51f;
        Camera c{center+offset,center,focal};
        // Fit the union of branches, keeping both ends visible on narrow windows.
        for(auto& ray:snapshot.parts)for(auto p:{ray.a,ray.b}){
            V d=p-c.eye;float z=dot(c.f,d);
            c.focal=std::min(c.focal,.87f*aspect*z/std::max(.01f,fabsf(dot(d,c.r))));
            c.focal=std::min(c.focal,.67f*z/std::max(.01f,fabsf(dot(d,c.u))));
        }
        return c;
    }
    static const char* name(Hit h,int room){
        static const char* names[]={"舱壁","遮光架","分束片","反射镜","取光器","低位环","高位环","入射面","出射面","全反射","红环","蓝环","引导环","集光器","滤轮","焦点环","暗环","靶面"};
        if(!room&&h==High)return "接收环";
        if(h==Wall&&room==3)return "联动闸板";
        if(!room&&h==Wall)return "舱壁";
        return names[h];
    }
    std::string why()const{
        const auto& p=current();
        switch(p.end){
        case FocusPort:return "此束已命中焦点环。五束光需要同时对准并匹配波段。";
        case EchoPort:return p.band==2?"暗环只响应琥珀光。":"光束落在暗环上，保持五束光同时命中。";
        case Screen:return "光束落在靶面，观察光斑散开的宽度与中心位置。";
        case Hull:return "光束未命中接收器，最终落在舱壁上。";
        case Wall:
            if(room==3)return "闸板挡住了光束。检查另一条光路能否维持开闸。";
            if(room==0)return "光斑落在舱壁上，接收环还没有收到光。";
            return p.b.y<4.8f?"光斑低于上层通光孔。观察升降镜的高度。":"光斑打在遮光架上，检查它与方孔的水平距离。";
        case Split:return "分束片将光量等分，一路直行，另一路向上反射。";
        case Mirror:return "反射改变光束方向，镜面保留入射光量的 95%。";
        case Winch:return p.energy<.75f?"已命中，但卷扬机需要至少 75% 的光量。":"卷扬机供能达标。恢复游戏后保持供能可展开浮桥。";
        case Low:return "低位环向温室输送白光，高位环负责另一条线路。";
        case High:return !room?"接收环已受光，连续保持 0.85 秒即可锁定。":"高位环接通，光导管将这一路送往日晷。";
        case Entry:if(room==4)return p.band==2?"蓝光进入凸透镜，折射率 1.62。":"琥珀光进入凸透镜，折射率 1.50。";
        return p.band==1?"红光进入玻璃，折射率为 1.46。":"蓝光进入玻璃，折射率为 1.64。";
        case Exit:return "光束离开玻璃进入空气，在第二个界面再次偏折。";
        case Total:return "入射角超过临界角，光束在玻璃内部发生全反射。";
        case RedPort:case BluePort:
            if((p.end==RedPort)!=(p.band==1))return "光束命中了接收环，但颜色与接收环不匹配。";
            if(p.energy<.18f)return "波段匹配，光量低于 18% 的启动门槛。检查滤轮。";
            return p.end==RedPort?"红环供能达标，可以启动除霜闸。":"蓝泵供能达标，锁紧水阀后可送往日晷。";
        case Valve:return p.band!=1?"引导环只接收红光。":p.energy<.36f?"红光低于 36% 的开闸门槛。":"引导环受光，闸板可以为蓝光让路。";
        case Collector:return p.band==1?(p.energy<.36f?"红路供能不足。":"红光已汇入中央，检查蓝路能否持续维持开闸。"):
            (p.energy<.18f?"蓝路低于 18% 的门槛。检查上游滤轮。":"蓝光在中央接替引导环，闸板可以保持开启。");
        case Polarizer:return routes.size()>1?"双谱模式会减光。按 Q 查看另一波段。":"滤轮选出一个波段，另一波段被挡住。";
        }
        return {};
    }
};
}
