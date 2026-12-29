// Local calibration holds the avatar still. The optical state always lives in World.
    bool bench=false,angles=true;
    float blend=0;
    void dismiss(){bench=false;blend=0;}
    void tutorial(){
        visit(1,Network{});w.room=0;w.player={-9.4f,1.72f,0};
        view.yaw=0;view.pitch=-4;view.dist=17;
        w.rig.yaw=4;angles=true;w.tick(0);
    }
    V waypoint()const{return !w.lever?wakePanel:w.latched?V{5.3f,1.65f,0}:wakePivot;}
    int nearby()const{
        if(!walking()||w.won)return 0;
        auto nearTo=[&](V p,float dist){return horizontal(w.player,p)<=dist;};
        if(!w.room)return !w.latched&&nearTo(waypoint(),w.lever?2.42f:2.f)?1:0;
        if(w.room==1)return nearTo(w.rig.plate(),2.29f)?1:0;
        if(w.room==2)return nearTo(prismOrigin,2.54f)||nearTo({-6.5f,2,-2.3f},1.8f)?1:0;
        for(int b:{1,2})if(nearTo(Network::pivot(b),2.18f))return b;
        return 0;
    }
    void calibrate(){
        if(bench){bench=false;return;}
        int id=nearby();
        if(!w.room&&!w.lever&&id){w.lever=1;stamp=0;return;}
        if(!id){say(view.top?"Tab   先返回步行视角":"再走近一点，靠近亮起的标记");return;}
        chosen=id;bench=true;panTime=stamp=0;ui=true;
    }
    Camera stationView(Camera base)const{
        if(blend<=0)return base;
        Camera c=w.room==0?Camera{{.15f,9.65f,5.90f},{.65f,1.3f,1.31f},1.49f}:
            w.room==1?Camera{{-2.7f,8.17f,5.68f},{-2.4f,2.61f,.45f},1.43f}:
            w.room==2?Camera{{-.85f,10.1f,5.55f},{-1.f,1.88f,.91f},1.32f}:
            Camera{{-.46f,11.63f,6.69f},{.08f,1.8f,.4f},1.28f};
        float t=blend*blend*(3-2*blend);
        V eye=mix(base.eye,c.eye,t);
        // Keep the viewing axis well defined even if the player initially faces away.
        float az=atan2f(base.f.z,base.f.x);
        az+=std::remainder(atan2f(c.f.z,c.f.x)-az,2*pi)*t;
        float pitch=asinf(std::clamp(base.f.y,-1.f,1.f))*(1-t)+asinf(c.f.y)*t;
        V dir=V{cosf(az),0,sinf(az)}*cosf(pitch)+Y*sinf(pitch);
        return {eye,eye+dir,base.focal+(c.focal-base.focal)*t};
    }
