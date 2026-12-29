// Included in Play. Only the view and the interface may change here.
    int feedMode=1; // off, inset, enlarged
    bool walking()const{return !title&&!remote&&!view.top&&!view.inspect;}
    bool monitoring()const{return w.room!=4&&!trace.open()&&w.room!=0&&!bench&&blend<=0&&walking()&&ui&&!pause&&feedMode!=0;}
    float zoomFeed=0,backlight=0;
    bool foldsBack()const{
        if(w.room!=2||w.net.filter!=2)return false;
        for(const auto& seg:w.path.parts)if(seg.band==2&&seg.end==Total)return true;
        return false;
    }
    sf::FloatRect feedRect(float w,float h)const{
        float z=zoomFeed*zoomFeed*(3-2*zoomFeed);
        float width=336+408*z;
        float height=width*9/16+34;
        return {(w-36-width)*(1-z)+(w-width-310)*.5f*z,(h-139-height)*(1-z)+((h-height)*.5f-18)*z,width,height};
    }
    #include "telemetry.inl"
    bool atHandle()const{
        return w.room==1?w.nearLock():w.room==2&&len(w.player-crank)<2.1f&&w.player.x>1.79f;
    }
    float track()const{return w.room==1?lane:-4.45f;}
    bool offLane()const{return w.room<3&&phase()==2&&w.player.x<(w.room==1?-1.8f:.59f)&&fabsf(w.player.z-track())>.55f;}
    struct Cue{V p;const char* name;std::string help;};
    Cue cue()const{
        int k=phase();auto& n=w.net;
        if(w.room<3&&k==2){
            bool well=w.room==1;
            V handle=well?lock:crank;
            if(atHandle())return {handle,well?"机械桥锁":"黄铜手轮",well?"E   扣紧桥锁，让取光器沉下去":"E   锁紧水阀，让闸门保持开启"};
            if(offLane())return {{well?-2.45f:-.42f,.24f,track()},well?"桥头":"闸口","WASD   移到通道入口的黄线，再按 F 对正"};
            if(w.player.x>(well?1.84f:1.8f))return {handle,well?"机械桥锁":"黄铜手轮","T   看向标记，走近后按 E 操作"};
            return {handle,well?"对岸桥锁":"黄铜手轮",well?"F   面向浮桥，按 W 沿青色箭头过桥":"F   面向闸门，按 W 沿青色箭头穿过"};
        }
        if(w.room==1){
            if(k==0)return {w.rig.plate(),"分束片","卷扬机需要 75% 光量。Q   调分束片，L   看光路"};
            if(k==1)return {{0,.24f,lane},"浮桥",w.charge<.6f?"光束正集中到卷扬机，保持供能":"卷扬机已启动，等桥面完全铺开"};
            if(w.rig.sink<1)return {w.rig.winch(),"取光器","桥锁已扣紧，取光器下沉后光会直达低位环"};
            if(k>=4)return {high,"高位环","两路光已到位，保持镜面不动"};
            if(w.withdrawn)return {w.rig.plate(),"分束片","低位已有光，高位仍暗。Q   改变光束分配"};
            if(w.rig.slide>0)return {w.rig.plate(),"分束片","分束片正在归位，观察向上分出的光"};
            if(!w.raised||w.rig.lift<1)return {w.rig.mirror(),"升降镜",w.raised?"镜面上升中，观察光线与方孔的高度":"空格   调节镜面高度，观察遮光板上的方孔"};
            if(!feedMode)return {w.rig.mirror(),"升降镜","← →   调镜，让光穿过方孔    ·    Shift 精调"};
            return {w.rig.mirror(),"升降镜","← →   调镜，让光穿过方孔    ·    小窗竖线是光斑，青色是方孔"};
        }
        if(w.room==2){
            if(k==1)return {{1.2f,1.5f,-4.45f},"除霜闸","红环已亮，保持光路直到闸门完全开启"};
            if(k>=4)return {bluePort,"蓝环","蓝环已亮，保持供能直到水泵启动"};
            if(n.filter!=(n.pin?2:1))return {{-6.5f,2,-2.3f},"滤轮",n.pin?"水阀已锁紧。Q   切换滤轮，给蓝泵供能":"Q   切换滤轮，观察红光能否单独为闸门供能"};
            if(foldsBack())return {prismOrigin,"三棱镜","蓝光折回去了。← →   转动棱镜，先让光从另一侧射出"};
            return {prismOrigin,"三棱镜",n.pin?"← →   转动棱镜，将蓝光送进蓝环    ·    Shift 精调":"← →   转棱镜，将红光送进红环    ·    Shift 精调"};
        }
        if(k==0)return {Network::pivot(2),"蓝光入口","V   连接温室，检查蓝光的滤轮和棱镜"};
        if(k>=4)return {targetSun,"集光器","红蓝两束光已汇合，保持镜面不动"};
        int wanted=k==2?2:1;
        if(chosen!=wanted)return {Network::pivot(wanted),wanted==1?"红镜":"蓝镜",wanted==2?"引导环已供能。Q   切换到蓝镜":k==3?"蓝光已接力。Q   切回红镜":"蓝光被闸板挡住。Q   切换到红镜"};
        return {Network::pivot(chosen),chosen==1?"红镜":"蓝镜",k==1?"← →   调红镜，先让左侧小环亮起":k==2?"← →   调蓝镜，尝试用中央集光器维持开闸":"← →   转动红镜，让第二束光也进入集光器"};
    }
    // T turns the player's head. F keeps the exact walking axis even if W is already held.
    bool axial=false;
    float panTime=0,panDuration=0,panYaw=0,panPitch=0,panFrom=0,panUp=0;
    void pan(float yaw,float pitch){
        axial=false;panFrom=view.yaw;panUp=view.pitch;panYaw=std::remainder(yaw-panFrom,360.f);
        panPitch=pitch-panUp;panTime=panDuration=.27f+fabsf(panYaw)*.0042f;
    }
    void focus(){
        if(!walking())return;
        if(feedMode==2)feedMode=1;victoryWait=0;
        V d=cue().p-w.player;
        pan(atan2f(d.z,d.x)*180/pi,std::clamp(atan2f(d.y,hypotf(d.x,d.z))*180/pi,-74.f,74.f));
        stamp=0;
    }
    void updatePan(float dt){
        if(panTime<=0)return;
        panTime=std::max(0.f,panTime-dt);
        float t=1-panTime/panDuration;t=t*t*(3-2*t);
        view.yaw=std::remainder(panFrom+panYaw*t,360.f);view.pitch=panUp+panPitch*t;
    }
    // Each feed watches a physical part of this same level; ease its framing as machines move.
    Camera watch()const{
        if(w.room==1){
            float a=sat(w.bridge*1.25f),b=sat(w.lever*.5f+w.rig.sink*.5f);
            return {mix(mix({-5.65f,3.35f,-4.3f},{-3.25f,3.34f,-4.83f},a),{-4.05f,6.68f,-4.94f},b),
                    mix(mix({-3.91f,1.47f,0},{.2f,.25f,-2.6f},a),{-.62f,3.76f,.74f},b),
                    (1.68f-.24f*a)*(1-b)+1.49f*b};
        }
        if(w.room==2){
            float t=backlight*backlight*(3-2*backlight);
            return {mix({1.55f,4.6f,3.03f},{-3.2f,5.91f,2.02f},t),mix({5.5f,2,3.08f},{-4.02f,2,-1.6f},t),1.91f-.4f*t};
        }
        return {{-1.55f,7.36f,-1.45f},{3.65f,1.48f,-1.45f},1.64f};
    }
    std::string watchLabel()const{
        int k=phase();
        if(w.won)return w.room==1?"双环已点亮":w.room==2?"供水已恢复":"日晷已启动";
        if(w.room==1){
            if(!k)return "卷扬机  /  需 75%";
            if(k==1)return w.bridge>0?"浮桥展开  "+std::to_string(int(w.bridge*100))+"%":"卷扬机蓄能";
            if(k==2)return "浮桥已接通";
            if(w.rig.sink<1)return "取光器下沉";
            if(k==4)return "双环同步";
            if(w.withdrawn||w.rig.slide>.4f)return "高位环缺光";
            if(w.path.parts.back().end==Wall)return "光束被挡板截住";
            return "高位环未命中";
        }
        if(foldsBack())return "蓝光在棱镜内全反射";
        if(w.room==2)return k>=4?"蓝泵供能中":k==2?"红闸已开启":k==1?"红闸开启中":w.net.filter==0?"双谱功率不足":w.net.pin?"蓝环  /  水泵":"红环  /  除霜闸";
        return k==0?"上游供能不足":k==1?"左侧引导环":k==2?(w.net.shutter>=1?"蓝路已开放":"蓝路闸板下降"):k==3?"蓝路已接力":"双光汇合";
    }
    float victoryWait=0;
