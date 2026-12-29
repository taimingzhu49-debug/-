// A biconvex lens. Both the tessellation and the ray solver use these dimensions.
struct Afterglow {
    static constexpr float R=5.75f,half=.31f,rim=1.62f,y=2.1f,port=.112f;
    float x=-2.5f,z=0,drop=0,hold=0,echo=0;
    bool open=false,blue=false,found=false;
    int hits=0,ghost=0;
    std::array<float,5> spots{};
    float planeX()const{return open?5.35f:1.f;}
    float offset()const{return open?.58f:0.f;}
    float index()const{return blue?1.62f:1.50f;}
    V center()const{return {x,y,z};}
    bool matches()const{return open==blue;}
    static float surface(float r){return half-R+sqrtf(R*R-r*r);}
    void slide(float forward,float side){
        x=std::clamp(x+forward,-6.25f,open?2.2f:-.92f);
        if(open)z=std::clamp(z+side,-.74f,.74f);
    }
    // A parallel incident bundle fits inside the clear aperture at all legal offsets.
    // First root at the entrance, far root at the exit. Normal opposes the incident ray.
    bool through(Ray& ray,int face,Path& path)const{
        V c=center()+X*((R-half)*face);
        V oc=ray.o-c;
        float b=dot(oc,ray.d),k=b*b-dot(oc,oc)+R*R;
        if(k<0)return false;
        float t=-b-face*sqrtf(k);
        if(t<eps)return false;
        V hit=ray.at(t),n=unit(hit-c)*float(face);
        if(hypotf(hit.y-y,hit.z-z)>rim+eps)return false;
        auto bent=refract(ray.d,n,face==1?1/index():index());
        path.parts.push_back({ray.o,hit,n,bent.internal?Total:face==1?Entry:Exit,.2f,blue?2:0});
        if(bent.internal)return false;
        ray={hit,bent.dir};return true;
    }
    void cast(Path& path){
        path.parts.clear();path.motor=path.U=path.L=0;hits=ghost=0;
        for(int i=0;i<5;i++){
            Ray ray{{-8.28f,y,(i-2)*.42f},X};
            spots[i]=farT;
            if(!through(ray,1,path)||!through(ray,-1,path))continue;
            V target{planeX(),y,offset()},hidden{planeX(),y,-.58f};
            float t=plane(ray,target,-X);
            if(t>=farT)continue;
            V p=ray.at(t);spots[i]=p.z;
            bool ok=len(p-target)<=port, secret=open&&len(p-hidden)<=port;
            hits+=int(ok);ghost+=int(secret);
            path.parts.push_back({ray.o,p,-X,secret?EchoPort:ok?FocusPort:Screen,.2f,blue?2:0});
        }
        if(matches())path.U=hits*.2f;
        if(!blue)path.L=ghost*.2f;
    }
    void update(Path& path,float dt,bool& won,float& dawn){
        if(!won){
            cast(path);drop=towards(drop,open?1.f:0.f,dt*1.35f);
            bool ready=!open||drop==1.f;
            hold=matches()&&hits==5&&ready?sat(hold+dt/.8f):0;
            if(!found){
                echo=ghost==5&&!blue&&ready?sat(echo+dt/.8f):0;
                if(echo>=1)found=true;
            }
            if(hold>=1){
                if(open)won=true;
                else {open=true;hold=0;cast(path);}
            }
        }
        if(won)dawn=sat(dawn+dt*.38f);
    }
};
