#pragma once
#include "optics.hpp"
#include <cstdint>
namespace arc {
struct Material{
    V albedo;
    float metal,rough,kind,power;
    Material(unsigned rgb,float m=0,float r=.5f,float k=0,float e=0):albedo{((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f},metal(m),rough(r),kind(k),power(e){}
};
inline Material light(unsigned rgb,float power=1){return {rgb,0,.5f,1,power};}
inline const Material enamel{0xe1dfcf,.13f,.34f},bright{0xfff6df,.1f,.29f},bronze{0xc88a46,.77f,.29f},gold{0xeab469,.82f,.24f},iron{0x485665,.69f,.4f},chrome{0xaab6bb,.91f,.22f},voidM{0x0a1420,.17f,.68f},black{0x192433,.35f,.48f},deck{0x3a495c,.42f,.39f,2},navy{0x243549,.34f,.52f},amber=light(0xffaf47,1.25f),ice=light(0x69eafa,1.32f),whiteHot=light(0xffe6a1,2.4f),glass{0x8ee2ef,.4f,.18f,5},spec{0x92c9ee,.95f,.06f,4},space{0,0,0,3},iris{0,0,0,6};
struct Vertex{V p,n,col;float metal,rough,kind,power;};
struct Mesh {
    std::vector<Vertex> v;
    void pt(V p,V n,Material m){v.push_back({p,n,m.albedo,m.metal,m.rough,m.kind,m.power});}
    void quad(V a,V b,V c,V d,Material m,V n={},V l={}){
        if(dot(n,n)<.01f)n=unit(cross(b-a,c-a));if(dot(l,l)<.01f)l=n;
        pt(a,n,m);pt(b,l,m);pt(c,l,m);pt(c,l,m);pt(d,n,m);pt(a,n,m);
    }
    void sheet(V p,V a,V b,Material m){quad(p-a-b,p+a-b,p+a+b,p-a+b,m);}
    void block(V p,V a,V b,V c,Material m){
        sheet(p+a,b,c,m);sheet(p-a,b,-c,m);
        sheet(p+b,c,a,m);sheet(p-b,c,-a,m);
        sheet(p+c,a,b,m);sheet(p-c,a,-b,m);
    }
    void box(V p,V size,Material m){block(p,X*(size.x*.5f),Y*(size.y*.5f),Z*(size.z*.5f),m);}
    void box(Box b,Material m){box((b.hi+b.lo)*.5f,b.hi-b.lo,m);}
    // Curved parts share analytic normals, including tapered bevels.
    void ring(V p,V ax,float inner,float outer,float depth,Material m,int count=48,float start=0,float end=2*pi,float bevel=0){
        ax=unit(ax); V a=unit(cross(ax,fabsf(ax.y)>.95f?Z:Y)), b=cross(ax,a);
        auto at=[&](float f){return a*cosf(f)+b*sinf(f);};
        V h=ax*(depth*.5f);V u=at(start);
        float e=std::min({bevel,depth*.45f,(outer-inner)*.44f});V h2=h-ax*e;
        for(int i=1;i<=count;i++){
            V w=at(start+(end-start)*i/count);
            quad(p-h2+u*outer,p-h2+w*outer,p+h2+w*outer,p+h2+u*outer,m,u,w);
            if(inner>0)quad(p-h+u*inner,p-h+w*inner,p+h+w*inner,p+h+u*inner,m,-u,-w);
            for(float s:{-1.f,1.f}){
                V o=p+h*s;
                quad(o+u*inner,o+w*inner,o+w*(outer-e),o+u*(outer-e),m,ax*s);
                if(e>0)quad(o+u*(outer-e),o+w*(outer-e),p+h2*s+w*outer,p+h2*s+u*outer,m,unit(u+ax*s),unit(w+ax*s));
            }
            if(end-start<6.281f && (i==1||i==count)){
                V t=i==1?u:w;quad(p-h+t*inner,p-h+t*outer,p+h+t*outer,p+h+t*inner,m);
            }
            u=w;
        }
    }
    void cyl(V p,V n,float r,float h,Material m,int s=36,float bevel=0){ring(p,n,0,r,h,m,s,0,2*pi,bevel);}
    void pipe(V a,V b,float r,Material m,int s=10){cyl((a+b)*.5f,b-a,r,len(b-a),m,s);}
    void cable(V p,V a,V b,V q,float r,Material m){
        V prev=p;
        for(int i=1;i<=20;i++){float t=i/20.f,s=1-t;
            V next=p*(s*s*s)+a*(3*s*s*t)+b*(3*t*t*s)+q*(t*t*t);
            pipe(prev,next,r,m);prev=next;
        }
    }
    void bolt(V p,V n,float r){
        cyl(p,n,r,.6f*r,chrome,6);cyl(p+n*(r*.33f),n,r*.49f,r*.12f,voidM,6);
    }
};
}
