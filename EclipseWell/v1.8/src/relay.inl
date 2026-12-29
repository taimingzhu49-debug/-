// Included in namespace arc. Dimensions are metres. Optical surfaces also drive the mesh.
constexpr V prismOrigin{-3.5f,2,-2.3f},lamp2{-8.3f,2,-2.3f},crank{2.95f,1.02f,-3.59f};
constexpr V redPort{5.5f,2,2.43f},bluePort{5.5f,2,3.77f};
constexpr V targetSun{5.4f,2,0},pilot{5.4f,2,-5.0f};
constexpr Box limits{{-10.36f,0,-6.83f},{8.32f,10,6.83f}};
struct Prism {
    V v[3];
    explicit Prism(float yaw){
        V u=heading(yaw),z=heading(yaw+90);
        v[0]=prismOrigin-z*1.6f;
        for(int j:{1,2})v[j]=prismOrigin+z*1.5f+u*(3.1f*tanf(rad(23))*(j==1?1.f:-1.f));
    }
    V normal(int i)const{
        V n=unit(cross(Y,v[(i+1)%3]-v[i]));
        return dot(n,v[i]-prismOrigin)>0?n:-n;
    }
    bool trace(Ray&r,Path&p,int band,float index,float power)const{
        bool inside=false;
        for(int bounce=0;bounce<8;bounce++){
            V n{};float best=farT;
            for(int i=0;i<3;i++){
                V a=v[i],b=v[(i+1)%3];float d=rect(r,(a+b)*.5f,normal(i),unit(b-a),len(b-a)*.5f,.88f);
                if(d<best){best=d;n=normal(i);}
            }
            if(best==farT)return false;
            if(dot(n,r.d)>0)n=-n;
            auto bend=refract(r.d,n,inside?index:1.f/index);
            V q=r.at(best);p.parts.push_back({r.o,q,n,bend.internal?Total:inside?Exit:Entry,power,band});
            r={q,bend.dir};
            if(!bend.internal){if(inside)return true;inside=true;}
        }
        return false;
    }
};
struct Network{
    float prism=0,red=4,blue=4,door=0,shutter=0,warm=0;
    int filter=0;bool pin=false;
    // Relay 01 is powered by the actual latched beam from the well.
    float upstream=.475f,white=.5f;
    static V pivot(int b){return {-3.6f,2,b==1?-3.55f:3.55f};}
    static V incident(int b){return b==1?Z:-Z;}
    V face(int b)const{return unit(heading(b==1?red:blue)-incident(b));}
    Box shade()const{return {{.04f,1.04f-shutter*3.15f,.24f},{.32f,2.96f-shutter*3.15f,6.31f}};}
    Path rain()const{
        Path p;Prism wedge(prism);
        V select{-6.5f,2,-2.3f};p.parts.push_back({lamp2,select,-X,Polarizer,white,0});
        for(int b:{1,2}){
            if(filter!=0&&filter!=b)continue;
            float watt=white*.5f*(filter==0?.41f:.975f);
            Ray r{select,X};
            if(!wedge.trace(r,p,b,b==1?1.46f:1.64f,watt))continue;
            float best=boxHit(r,limits);Hit hit=Hull;
            for(auto pair:{std::pair<V,Hit>{redPort,RedPort},{bluePort,BluePort}}){
                float d=disc(r,pair.first,-X,.5f);
                if(d<best){best=d;hit=pair.second;}
            }
            if(hit==RedPort&&b==1)p.L=watt;
            if(hit==BluePort&&b==2)p.U=watt;
            p.parts.push_back({r.o,r.at(best),-X,hit,watt,b});
        }
        return p;
    }
    Path dial()const{
        Path p;
        // Both receivers are recollimated at duct exits. No free energy on a miss.
        const float supply=pin?rain().U:0;
        for(int b:{1,2}){
            float energy=b==1?upstream:supply;
            if(energy<=0)continue;
            V d=incident(b),center=pivot(b),n=face(b);
            Ray r{center-d*2.63f,d};
            float t=disc(r,center,n,.76f);if(t==farT)continue;
            V q=r.at(t);p.parts.push_back({r.o,q,n,Mirror,energy,b});energy*=.95f;
            r={q,reflect(d,n)};
            float best=boxHit(r,limits);Hit hit=Hull;
            auto test=[&](float distance,Hit h){if(distance<best){best=distance;hit=h;}};
            test(boxHit(r,shade()),Wall);test(disc(r,pilot,-X,.54f),Valve);test(disc(r,targetSun,-X,.64f),Collector);
            if(hit==Valve&&b==1)p.motor=energy;
            if(hit==Collector)(b==1?p.L:p.U)=energy;
            p.parts.push_back({r.o,r.at(best),-X,hit,energy,b});
        }
        return p;
    }
    Path solve(int room,float dt,V player){
        if(room==2){
            auto p=rain();
            warm=p.L>=.18f?std::min(.45f,warm+dt):0;
            bool brake=door==1&&player.x>.54f;
            door=towards(door,(pin||brake||warm>=.45f)?1.f:0.f,dt*1.06f);
            return p;
        }
        auto p=dial();
        // The pilot pulls up the shutter. Once blue reaches the core it holds the same circuit.
        shutter=towards(shutter,p.motor>=.36f||p.U>=.18f?1.f:0.f,dt*.82f);
        return dial();
    }
    bool clear(V p,int room)const{
        auto nearAt=[&](V c,float radius){return len(V{c.x-p.x,0,c.z-p.z})<radius;};
        if(room==2){
            if(fabsf(p.x-1.2f)<.62f&&(door<1||fabsf(p.z+4.45f)>.72f))return false;
            return !nearAt(prismOrigin,1.86f)&&!nearAt(lamp2,.97f)&&!nearAt({-6.5f,2,-2.3f},.69f)
            &&!nearAt(redPort,.9f)&&!nearAt(bluePort,.9f)&&!nearAt(crank,.62f);
        }
        return !nearAt(pivot(1),1.12f)&&!nearAt(pivot(2),1.12f)&&!nearAt(targetSun,1.15f)&&!nearAt(pilot,1)
            &&!(fabsf(p.x-.18f)<.48f&&p.z>-.05f)&&p.x<6.65f;
    }
};
