#pragma once
#include "play.hpp"
#include <cstdint>
#include <vector>
namespace arc {
// Procedural foley library at 48 kHz. Created once, then shared by the mixer and the export tool.
struct Score {
    static constexpr int hz=48000;
    enum Bus { Music, Steps, Device };
    enum Clip { Boot, Grate, Tile, Switch, Catch, Key, Glass, Felt, Count };
    using Buffer=std::vector<float>;
    std::array<Buffer,Count> sounds;
    std::array<Buffer,3> alternate;
    struct Random {
        unsigned x;
        float next(){x=1664525u*x+1013904223u;return float(x>>8)/8388608.f-1;}
    };
    Random rnd{94115};
    static float sinC(float turns){return sinf(turns*2*pi);}
    static float env(float t,float attack,float decay){
        return t<=0?0.f:(1-expf(-t/attack))*expf(-t/decay);
    }
    struct Colour {
        float a=0,b=0,c=0,d=0;
        void advance(float x){
            a+=.022f*(x-a);b+=.077f*(x-b);c+=.22f*(x-c);d+=.51f*(x-d);
        }
        float body()const{return 7.f*(b-a);}
        float grain()const{return 4.f*(c-b);}
        float fine()const{return 2.5f*(d-c);}
    };
    static Buffer design(Clip id,bool alt=false){
        float duration=id==Felt?8.1f:id==Key?6.8f:id==Glass?2.6f:.39f;
        Buffer clip(size_t(hz*duration));
        Random noise{345407u+2543u*id+unsigned(alt)*96579u};Colour colour;float lpf=0,residue=0;
        for(size_t i=0;i<clip.size();i++){
            float t=float(i)/hz;
            colour.advance(noise.next());
            float x=0;
            if(id<=Tile){
                // A brushed sole, a short heel compression and a quieter forefoot, with surface resonances.
                float q=t-(alt?.022f:.034f),toe=t-(id==Grate?.094f:alt?.086f:.123f);
                float sole=env(t,.026f,.039f)+.66f*env(toe,.027f,.045f);
                float heel=env(q,.0049f,.034f),roll=env(toe,.009f,.027f);
                float seat=env(q,.004f,.032f)*(.50f*sinC(106*q+.61f*(1-expf(-q*58)))+
                    .27f*sinC(183*q)+.17f*sinC(265*q));
                residue+=.024f*(colour.body()-residue);
                x=(alt?.074f:.093f)*seat+(.103f*residue+.029f*colour.body()+.010f*colour.grain())*(heel+(alt?.73f:.40f)*roll);
                x+=(alt?.017f:.011f)*sole*(colour.grain()+.24f*colour.fine());
                x+=(alt?.016f:.021f)*roll*(sinC(toe*128)+.41f*sinC(toe*222));
                if(id==Grate){
                    x+=env(q,.0019f,.057f)*(.013f*sinC(412*q)+.007f*sinC(686*q)+.0038f*sinC(1122*q));
                    x+=.012f*colour.fine()*(env(q,.001f,.009f)+.52f*roll);
                }
                if(id==Tile){
                    x+=.007f*colour.grain()*env(toe,.007f,.041f);
                    x+=.014f*env(q,.002f,.036f)*(sinC(q*323)+.44f*sinC(q*592));
                }
                lpf+=.27f*(x-lpf);
                x=lpf;
            }else if(id==Switch||id==Catch){
                float q=t-(id==Switch?.029f:.064f);
                float edge=env(t,.0008f,.0049f)+.69f*env(q,.001f,.009f);
                x=edge*(.036f*colour.grain()+.023f*colour.fine()+.035f*sinC(1531*t));
                x+=env(t,.0016f,.018f)*(.034f*sinC(652*t)+.021f*sinC(821*t));
                x+=env(q,.002f,.029f)*(.025f*sinC(393*q)+.009f*sinC(1090*q));
                if(id==Catch)x+=env(q,.0031f,.038f)*(.055f*sinC(132*q)+.026f*sinC(312*q)+.024f*colour.body());
            }else if(id==Felt){
                float f=220*t;
                x=env(t,.85f,2.12f)*(.76f*sinC(f)+.32f*sinC(f*.997f)+.24f*sinC(f*1.49831f)+.19f*sinC(f*2.0017f));
            }else if(id==Key){
                // One softly damped key. The room and the notes are deliberately separated by silence.
                float f=220.f*t;
                x=env(t,.012f,1.34f)*(.62f*sinC(f)+.31f*sinC(f*1.0016f))
                   +.24f*env(t,.012f,.71f)*sinC(2.002f*f)+.15f*env(t,.009f,.34f)*sinC(3.006f*f)
                   +.033f*env(t,.004f,.098f)*sinC(4.015f*f);
            }else{
                float f=440*t;
                x=env(t,.009f,.35f)*sinC(f)+.20f*env(t,.005f,.22f)*sinC(2.004f*f)
                  +.108f*env(t,.004f,.084f)*sinC(3.91f*f);
            }
            clip[i]=x*sat((duration-t)*26.f);
        }
        return clip;
    }
    struct Voice{
        const Buffer* data=nullptr;
        float phase=0,rate=1,l=0,r=0;
        int delay=0,bus=0;
    };
    std::array<Voice,48> voices{};
    void sound(Clip id,Bus bus,float level,float rate=1,float pan=0,float delay=0){
        for(auto& v:voices)if(!v.data){
            float gain=level*(id<=Tile?.96f:1.f);
            v={bus==Steps&&pan>0?&alternate[id]:&sounds[id],0,rate,gain*sqrtf(1-pan),gain*sqrtf(1+pan),int(delay*hz),int(bus)};return;
        }
    }
    struct Stereo {float l=0,r=0;};
    // Two offset low-passed returns on the music bus. Dry impacts remain local and short.
    std::array<std::vector<Stereo>,2> early{std::vector<Stereo>(3711),std::vector<Stereo>(3711)};
    void roomTap(Stereo& s,int which){
        auto& ring=early[which];size_t p=tapWrite;
        auto a=ring[(p+2351)%3711],b=ring[(p+1761)%3711],c=ring[p];
        ring[p]={s.l+.21f*c.r,s.r+.20f*c.l};
        s.l+=.13f*a.r+.09f*b.l+.065f*c.r;
        s.r+=.09f*a.l+.13f*b.r+.065f*c.l;
    }
    unsigned tapWrite=0;
    std::vector<Stereo> space=std::vector<Stereo>(13447);
    int write=0;Stereo damp;
    void reflection(Stereo& s){
        Stereo a=space[(write+1374)%space.size()],b=space[write];
        damp.l+=.14f*(a.r-damp.l);damp.r+=.14f*(b.l-damp.r);
        space[write]={s.l+.37f*damp.l,s.r+.36f*damp.r};
        s.l+=.38f*damp.l;s.r+=.38f*damp.r;
        if(++write==int(space.size()))write=0;
    }
    int lastRoom=-1,stepIndex=0,page=0,note=0,serial=0;
    int lastTrace=-1,priorEntry=-1;
    float lastSweep=0;
    bool lastTitle=false,priorTop=false,priorRemote=false;
    float gain[3]{},master=0,walked=0,nextStep=.61f;
    int quiet=0,sinceStep=hz,sinceChime=hz,sinceMove=hz;
    uint64_t beat=0;
    V lastPos{};
    World old;
    Score(){
        for(int i=0;i<Count;i++)sounds[i]=design(Clip(i));
        for(int i=0;i<3;i++)alternate[i]=design(Clip(i),true);
    }
    void preview(int row){
        for(auto& v:voices)if(v.data&&v.bus!=Music)v.data=nullptr;
        if(row==1)sound(Key,Music,.045f,1.4983f);
        if(row==2){sound(Boot,Steps,1.02f,1,-.13f);sound(Boot,Steps,1.09f,.94f,.13f,.42f);}
        if(row==3){sound(Switch,Device,.83f);sound(Glass,Device,.041f,1.4983f,0,.11f);}
    }
    float drive=0,speed=0,angle=0,direction=0,sideTarget=0,load=0;
    Colour friction;
    Random motorNoise{71};
    void servo(Stereo& s){
        drive+=.00068f*(load-drive);
        if(drive<.00001f&&load==0){drive=0;return;}
        speed+=.00029f*((load>0?1.f:0.f)-speed);
        direction+=.001f*(sideTarget-direction);
        angle+=(143+63*speed)/hz;if(angle>1)angle-=1;
        friction.advance(motorNoise.next());
        float sample=drive*(.007f*sinC(angle)+.004f*sinC(2*angle)+.004f*friction.body()+.002f*friction.grain());
        s.l+=sample*(1-direction);s.r+=sample*(1+direction);
    }
    void phrase(int room,bool title){
        // A small suspended motif, transposed and revoiced in each chamber. Times are in seconds.
        static constexpr float times[]={0,.36f,1.8f,4.6f,9.4f,9.78f,12.1f,16.2f,21.1f};
        static constexpr int melody[][9]={
            {0,7,14,12,-5,4,7,2,7},{-5,7,12,16,-3,4,14,7,2},
            {2,9,16,14,-2,5,12,9,5},{-3,4,12,9,0,7,14,16,19}};
        if(beat>=uint64_t(26*hz)){beat=0;note=0;page++;}
        if(note<9&&beat>=uint64_t(hz*times[note])){
            int row=(room+3+page)%4;
            int pitch=melody[row][note]+(room==2?5:room==3?2:0);
            if(note==0||note==4)sound(Felt,Music,.029f,exp2f((pitch-5)/12.f),note==0?.22f:-.22f);
            float level=(title?.051f:.037f)*(note%4==0?1.f:.79f);
            sound(Key,Music,level,exp2f(pitch/12.f),note%2?.19f:-.17f);
            note++;
        }
        ++beat;
    }
    void event(const Play&g,int frames){
        auto&a=g.w;auto& r=a.rig;
        if(g.chart&&g.record!=priorEntry)sound(Glass,Device,.025f,1.f+.093f*g.record);
        priorEntry=g.chart?g.record:-1;
        if(g.sweep>lastSweep){
            sound(Glass,Device,.038f,1.15f,-.3f);
            sound(Glass,Device,.032f,1.39f,.1f,.26f);
        }
        if(g.sweep>0&&g.sweep<1.03f&&lastSweep>=1.03f){
            sound(Key,Device,.056f,.84f,.27f);
            sound(Glass,Device,.029f,1.26f,-.25f,.19f);
        }
        lastSweep=g.sweep;
        bool cut=lastRoom!=a.room||lastTitle!=g.title||serial!=g.soundReset;
        if(cut){
            lastRoom=a.room;lastTitle=g.title;serial=g.soundReset;
            drive=load=0;sinceMove=hz;old=a;lastPos=a.player;walked=0;quiet=0;nextStep=.61f;sinceStep=hz;
            priorTop=g.view.top;priorRemote=g.remote;
            // No fake steps or impacts when loading a checkpoint or changing chapters.
            for(auto& v:voices)if(v.data&&v.bus!=Music)v.data=nullptr;
        }
        if(g.trace.open()&&!g.pause){
            const auto& tr=g.trace;
            int key=tr.selected*100+tr.cursor;
            if(tr.amount()<1)lastTrace=-1;
            else if(lastTrace!=key){
                float pan=std::clamp(tr.current().b.x*.06f,-.46f,.46f);
                sound(Glass,Device,.039f,1.f+.11f*std::min(5,tr.cursor),pan);
                lastTrace=key;
            }
            lastPos=a.player;load=0;return;
        }
        lastTrace=-1;
        if(g.pause||g.title){lastPos=a.player;load=0;return;}
        float delta=len(a.player-lastPos);lastPos=a.player;
        if(delta>.00001f&&delta<.63f&&!g.view.top&&!g.view.inspect){
            quiet=0;walked+=delta;
            if(walked>=nextStep&&sinceStep>int(.31f*hz)){
                float right=(stepIndex++%2?1.f:-1.f);
                bool bridge=a.room==1&&fabsf(a.player.x)<1.64f;
                Clip sole=bridge?Grate:a.room==2?Tile:Boot;
                float speed=1.f+.084f*rnd.next()+.021f*right;
                sound(sole,Steps,1.14f+.171f*rnd.next(),speed,right*.13f);
                walked-=nextStep;nextStep=1.56f+.062f*rnd.next();sinceStep=0;
            }
        }else if((quiet+=frames)>int(hz*.19f)){walked=0;nextStep=.61f;}
        sinceStep=std::min(hz,sinceStep+frames);
        sinceMove=std::min(hz,sinceMove+frames);sinceChime=std::min(hz,sinceChime+frames);
        auto cam=g.camera();
        auto side=[&](V pos){return dot(cam.r,unit(pos-cam.eye))*.48f;};
        V device=a.room==4?a.lens.center():!a.room?wakePivot:a.room==1?r.mirror():a.room==2||g.remote?prismOrigin:Network::pivot(g.chosen);
        auto& n=a.net;auto& m=old.net;
        bool latch=a.latched!=old.latched||n.pin!=m.pin;
        if(!a.room&&a.lever&&!old.lever)sound(Switch,Device,.88f,1.09f,side(wakePanel));
        bool select=a.withdrawn!=old.withdrawn||a.raised!=old.raised||n.filter!=m.filter;
        if(select||latch)sound(latch?Catch:Switch,Device,latch?1.45f:1.f,1+.053f*rnd.next(),side(device));
        if(a.room==4){
            if(a.lens.blue!=old.lens.blue)sound(Switch,Device,.68f,1.3f,side(device));
            if(a.lens.open!=old.lens.open)sound(Catch,Device,.92f,.88f,.15f);
            if(a.lens.found&&!old.lens.found)for(int k=0;k<3;k++)sound(Glass,Device,.052f,.86f+.32f*k,-.2f+k*.16f,k*.18f);
        }
        bool move=a.lens.x!=old.lens.x||a.lens.z!=old.lens.z||r.yaw!=old.rig.yaw||n.prism!=m.prism||n.blue!=m.blue||n.red!=m.red;
        bool heavy=a.lens.drop!=old.lens.drop||a.bridge!=old.bridge||n.shutter!=m.shutter||n.door!=m.door||r.lift!=old.rig.lift||r.sink!=old.rig.sink;
        if(heavy||move||r.slide!=old.rig.slide){
            sinceMove=0;load=heavy?1.f:.41f;
            sideTarget=side(a.bridge!=old.bridge?V{0,0,lane}:device);
        }else if(sinceMove>hz/23)load=0;
        if(int(a.bridge*6)!=int(old.bridge*6)&&(int(a.bridge*6)%2==0)){
            bool end=a.bridge>=1;
            sound(Catch,Device,end?1.04f:.40f,.70f+.07f*rnd.next(),side({0,0,lane}));
        }
        auto arrived=[](float x,float prev){return (x==1||x==0)&&x!=prev;};
        if(arrived(r.lift,old.rig.lift)||arrived(n.door,m.door)||arrived(n.shutter,m.shutter)||arrived(r.sink,old.rig.sink))
            sound(Catch,Device,1.18f,.88f,side(device));
        if(g.view.top!=priorTop||g.remote!=priorRemote)sound(Switch,Device,.47f,1.53f);
        priorTop=g.view.top;priorRemote=g.remote;
        if(a.won&&!old.won){
            for(int i=0;i<4;i++){
                constexpr float scale[]={.66742f,1.f,1.4983f,2.f};
                sound(Glass,Device,.068f-i*.008f,scale[i],-.27f+.18f*i,.19f*i);
                sound(Key,Music,.039f,scale[i],.22f-i*.14f,.18f*i+.11f);
            }
        }else if(sinceChime>int(.64f*hz)){
            float h=a.room==1?.4f:.18f;
            bool upper=a.path.U>=h&&old.path.U<h;
            bool lower=a.path.L>=h&&old.path.L<h;
            if(upper||lower){
                sound(Glass,Device,.046f,upper?1.4983f:1.f,upper?.22f:-.22f);
                sinceChime=0;
            }
        }
        old=a;
    }
    void render(const Play& g,short*out,int count){
        event(g,count);
        float levels[]={g.music*.1f,g.stepsLevel*.1f,g.effects*.1f};
        float target=(g.mute||g.pause)?0:g.volume*.29f;
        for(int i=0;i<count;i++){
            if(!g.pause)phrase(g.w.room,g.title);
            Stereo buses[3]{};
            for(auto&v:voices){
                if(!v.data)continue;
                if(v.delay>0){--v.delay;continue;}
                auto& buf=*v.data;int j=int(v.phase);
                if(size_t(j+1)>=buf.size()){v.data=nullptr;continue;}
                float x=buf[j]+(v.phase-j)*(buf[j+1]-buf[j]);v.phase+=v.rate;
                buses[v.bus].l+=x*v.l;buses[v.bus].r+=x*v.r;
            }
            servo(buses[Device]);reflection(buses[Music]);roomTap(buses[Steps],0);roomTap(buses[Device],1);tapWrite=(tapWrite+1)%3711;Stereo mix{};
            for(int k=0;k<3;k++){
                gain[k]+=.0021f*(levels[k]-gain[k]);
                mix.l+=buses[k].l*gain[k];mix.r+=buses[k].r*gain[k];
            }
            master+=.0036f*(target-master);
            for(float x:{mix.l,mix.r}){
                float y=x*master;
                *out++=short(31000*y/sqrtf(1.f+y*y));
            }
        }
    }
};
}
