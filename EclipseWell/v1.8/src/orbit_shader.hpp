#pragma once
namespace arc {
// Draw the archive at native resolution. Origin on the sky is lower left.
static const char* orbitFragment=R"ORBIT(
#version 120
uniform vec2 windowSize;
uniform float seconds,selection,longitude;
float hash(vec2 p){vec3 t=fract(p.xyx*vec3(.1031,.1030,.0973));t+=dot(t,t.yzx+33.33);return fract((t.x+t.y)*t.z);}
float noise2(vec2 p){
 vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
float mass(vec2 p){
 float n=0.;float amp=.52;
 for(int i=0;i<6;i++){n+=noise2(p)*amp;p=mat2(1.68,1.22,-1.22,1.68)*p+13.;amp*=.49;}
 return n;
}
vec3 field(vec2 p,float size){
 vec2 uv=p*size;vec2 cell=floor(uv);float id=hash(cell);
 vec2 c=fract(uv)-.23-.54*vec2(hash(cell+1.3),hash(cell+3.5));
 float lum=pow(id,14.)*(.86+.14*sin(id*79.+seconds*.74));
 return mix(vec3(.40,.66,1.),vec3(1.,.92,.77),hash(cell+7.))*lum*exp(-dot(c,c)*135.);
}
void main(){
 float scale=min(windowSize.x/1280.,windowSize.y/720.);
 vec2 uv=(gl_FragCoord.xy-windowSize*.5)/scale;
 vec2 p=(uv-vec2(205.,30.))/239.;
 vec3 tint=mix(vec3(.12,.52,.98),vec3(.26,.87,.79),smoothstep(.5,1.,selection));
 tint=mix(tint,vec3(1.,.43,.15),smoothstep(1.,2.,selection));
 tint=mix(tint,vec3(.58,.42,1.),smoothstep(2.,3.,selection));
 tint=mix(tint,vec3(.13,.86,.73),smoothstep(3.,4.,selection));
 vec3 col=vec3(.016,.035,.067)+field(uv,.065)+field(uv+2.,.135)*.52;
 float fog=mass(p*1.75+6.);
 col+=tint*.16*pow(fog,1.8)*exp(-abs(p.y-.31*p.x)*1.25);
 vec2 dir=normalize(vec2(.66,.74));
 vec2 sun=p-dir*1.02;float d=length(sun);
 col+=vec3(1.,.64,.29)*.017/(.008+d*d);
 col+=vec3(1.,.79,.57)*exp(-abs(sun.y)*162.)*exp(-d*2.3)*.48;
 float r=length(p);
 float a=atan(p.y,p.x);
 float edge=pow(max(dot(p/max(r,.0001),dir),0.),6.);
 col+=tint*(.5+1.8*edge)*exp(-abs(r-1.)*28.);
 if(r<=1.){
    vec3 N=vec3(p,sqrt(max(0.,1.-r*r)));
    vec3 light=normalize(vec3(dir,-.33+.04*selection));
    float nl=dot(N,light);
    float ca=cos(.35+seconds*.023+longitude),sa=sin(.35+seconds*.023+longitude);
    vec3 q=vec3(ca*N.x+sa*N.z,N.y,-sa*N.x+ca*N.z);
    vec2 map=vec2(q.x+q.z*.69,q.y+.3*q.z);
    float v=mass(5.4*map+13.);
    float ridge=mass(26.*map+3.*v);
    float land=smoothstep(.482,.53,v+.115*(ridge-.47));
    float cloud=mass(map*7.+vec2(v*.92+seconds*.003,ridge*.6));
    vec3 rock=mix(vec3(.033,.095,.155),vec3(.24,.36,.39)+.25*tint,land);
    rock*=.54+.80*ridge;
    rock=mix(rock,vec3(.72,.84,.94),smoothstep(.48,.77,cloud)*.88);
    col=rock*(.115+1.35*pow(max(0.,nl),.78));
    float towns=pow(noise2(map*274.),6.)*smoothstep(.5,.59,v)*(1.-smoothstep(.55,.64,v));
    col+=vec3(1.,.64,.23)*towns*(1.-smoothstep(-.24,.04,nl))*1.3;
    float rim=pow(1.-N.z,2.6);
    col+=tint*rim*(.61+1.9*edge)+vec3(.135,.265,.43)*pow(max(0.,nl),2.);
    col+=vec3(1.,.67,.34)*edge*exp(-abs(r-1.)*73.)*1.6;
 }
 vec2 rotated=mat2(.940,-.342,.342,.940)*p;
 for(int i=0;i<3;i++){
    vec2 e=rotated/vec2(1.44+.12*float(i),.365+.051*float(i));
    float radius=length(e);
    float stroke=abs(radius-1.)/max(fwidth(radius),.00001);
    if(rotated.y<0.||r>1.)col+=tint*(i==0?.48:.24)*exp(-stroke*1.32);
 }
 float dial=abs(r-1.174);
 if(dial<.028&&abs(sin(72.*a))<.125)col+=vec3(.4,.62,.76)*.35;
 col+=tint*.19*exp(-abs(r-1.147)*360.);
 col=mix(vec3(.018,.04,.074)+col*.04,col,smoothstep(-316.,-54.,uv.x));
 col*=1.-.83*smoothstep(143.,335.,-uv.y);
 col+=(hash(gl_FragCoord.xy)-.5)/255.;
 gl_FragColor=vec4(col,1.);
}
)ORBIT";
}
