// Included inside Play. Never infer a hit by extrapolating through an obstacle.
    struct PortView {
        V pos,normal;
        const char *name;
        float power,need;
        const char *reason;
        int band;
        Camera camera()const{
            V tangent=unit(cross(normal,Y));
            return {pos+normal*2.08f+Y*.55f+tangent*.64f,pos,2.43f};
        }
    };
    PortView instrument()const{
        const auto &p=w.path;
        auto stop=[&](int band)->Hit{
            for(auto i=p.parts.rbegin();i!=p.parts.rend();++i)if(i->band==band)return i->end;
            return Hull;
        };
        if(w.room==1){
            if(!w.latched)return {w.rig.winch(),-X,"卷扬机",p.motor,.75f,
                w.bridge>=1?"桥面展开，等待锁桥":p.motor>=.75f?"动力接通，浮桥升起":p.motor>0?"分光后功率不足":"取光器未受光",0};
            const char *cause=w.rig.sink<1?"正在释放低位光路":w.withdrawn||w.rig.slide>0?"分束片尚未归位":
                !w.raised||w.rig.lift<1?"镜面低于上层方孔":stop(0)==Wall?"光斑落在孔外的挡板上":
                p.U<.4f?"光束偏离高位环":p.L<.4f?"低位光量不足":"双环已对准，保持稳定";
            return {high,upperNormal(),"高位环",p.U,.4f,cause,0};
        }
        if(w.room==2){
            bool blue=w.net.pin;int b=blue?2:1;float value=blue?p.U:p.L;
            Hit hit=stop(b);
            const char *cause=value>=.18f?(blue?"蓝泵正在蓄能":w.net.door>=1?"闸门已开启，等待锁阀":"正在解除冰封"):
                !w.net.filter?"双谱分光，单路功率不足":w.net.filter!=b?"滤轮挡住了目标波段":
                foldsBack()?"蓝光在棱镜内全反射":hit==(blue?RedPort:BluePort)?"光打到了另一只接收环":"光束偏离接收面";
            return {blue?bluePort:redPort,-X,blue?"蓝泵":"红闸",value,.18f,cause,b};
        }
        if(w.net.rain().U<.18f)return {targetSun,-X,"中央蓝路",p.U,.18f,"上游供光不足，按 V 检查",2};
        if(p.U<.18f&&p.motor<.36f&&chosen==1)
            return {pilot,-X,"引导环",p.motor,.36f,p.L>0?"红光抵达中央，尚未引导":"引导环未受光",1};
        if(p.U<.18f)return {targetSun,-X,"中央蓝路",p.U,.18f,
            p.motor<.36f&&w.net.shutter<1?w.net.shutter==0?"闸板关闭，引导环未受光":"引导中断，闸板正在封闭":stop(2)==Wall?"闸板挡住了蓝光":"蓝光偏离中央接收面",2};
        return {targetSun,-X,"中央红路",p.L,.36f,p.L>=.36f?"两路已汇合，保持稳定":"蓝路接力成功，等待红光",1};
    }
    sf::FloatRect closeRect(float width,float height)const{
        auto r=feedRect(width,height);return {r.left+r.width+10,r.top,300,r.height};
    }
    bool closeUp()const{return monitoring()&&!w.won&&feedMode==2&&zoomFeed>.997f;}
