#pragma once
namespace arc{
const char* vertex=R"GLSL(
#version 120
uniform vec3 eye,forwardV,rightV,upV;
uniform vec2 lens;
uniform bool shadowPass;
varying vec3 P,N,attr,spos;
varying vec4 C;
void main(){
 P=gl_Vertex.xyz;N=gl_Normal;C=gl_Color;attr=gl_MultiTexCoord0.xyz;
 vec3 q=P-eye;
 vec3 L=normalize(vec3(1.,.46,-.11));
 vec3 R=normalize(cross(L,vec3(0,1,0)));
 vec3 T=cross(R,L);
 spos=vec3(dot(P,R)/11.5,dot(P,T)/12.,-dot(P,L)/20.);
 if(shadowPass){gl_Position=vec4(spos,1.);return;}
 float z=dot(q,forwardV);
 gl_Position=vec4(lens*vec2(dot(q,rightV),dot(q,upV)),z*1.000667-.080027,z);
}
)GLSL";
const char* depthShader=R"GLSL(
#version 120
void main(){
 float z=gl_FragCoord.z*255.;
 gl_FragColor=vec4(floor(z)/255.,fract(z),0.,1.);
}
)GLSL";
const char* fragment=R"GLSL(
#version 120
varying vec3 P,N,attr,spos;
varying vec4 C;
uniform vec3 eye;
uniform float dawn,time,zone;
uniform vec3 reflectAt;
uniform vec3 impact;
uniform vec4 redHit,blueHit;
uniform sampler2D shadowTex,deckMap,mirrorMap;
uniform int pass;
uniform vec4 section;
uniform vec2 frame;
uniform bool mirrored,polished,aerial;
float hash(vec2 p){
 vec3 a=fract(p.xyx*vec3(.1031,.103,.0973));
 a+=dot(a,a.yzx+33.33);return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
 vec2 i=floor(p),f=fract(p);
 f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+vec2(1)),f.x),f.y);
}
float sat(float x){return clamp(x,0.,1.);}
vec3 film(vec3 x){x=max(x,vec3(0));return sqrt(clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.));}
float castShadow(vec3 n){
 vec3 uv=spos*.5+.5;
 if(uv.x>.998||uv.y>.998||uv.x<.002||uv.y<.002)return 1.;
 float bias=.00042+.0015*(1.-abs(dot(n,normalize(vec3(1,.46,-.11)))));
 float lit=0.;
 for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j){
   vec2 d=texture2D(shadowTex,uv.xy+vec2(float(i),float(j))*.00056).rg;
   lit+=step(uv.z-bias,d.x+d.y/255.);
 }
 return lit/9.;
}
vec3 cosmos(vec3 d){
 vec2 uv=d.xz/(.34+abs(d.y));
 float h=d.y+.08*d.z-.21-.20*d.z*d.z;
 vec3 sky=vec3(.002,.007,.024)+vec3(.009,.029,.087)*noise(uv*6.);
 vec2 v=uv*154.;
 float star=hash(floor(v));
 sky+=vec3(.6,.76,1.)*smoothstep(.992,1.,star)*(1.-smoothstep(.04,.28,length(fract(v)-.5)));
 vec2 p=d.xz*13.+d.yy*24.;
 float cloud=noise(p)+noise(p*3.2)*.6+noise(p*10.)*.32+noise(p*44.)*.2;
 vec3 planet=mix(vec3(.009,.031,.087),vec3(.18,.42,.74),smoothstep(.96,1.61,cloud));
 sky=mix(planet*exp(min(h*6.,0.)),sky,smoothstep(-.004,.004,h));
 sky+=vec3(.095,.38,.94)*exp(-abs(h)*25.)+vec3(.56,.88,1.1)*exp(-abs(h)*180.);
 return sky;
}
vec3 env(vec3 r){
 float band=pow(max(0.,r.y*.76+.24),4.);
 float strip=smoothstep(.91,.999,cos(atan(r.z,r.x)*12.))*smoothstep(.04,.37,r.y);
 return mix(vec3(.034,.046,.072),vec3(.33,.56,.87),sat(.57+r.y*.64))+
        vec3(.97,.72,.43)*(band+strip*1.9)+vec3(.21,.38,.6)*(1.-smoothstep(.0,.03,abs(r.y-.19)));
}
vec3 brdf(vec3 n,vec3 v,vec3 l,vec3 rgb,float m,float r){
 float a=r*r,b=a*a;vec3 h=normalize(l+v);
 float nl=sat(dot(n,l)),nv=max(.01,dot(n,v)),nh=sat(dot(n,h));
 float q=nh*nh*(b-1.)+1.;
 float D=b/(3.14159*q*q+.00001),k=(r+1.)*(r+1.)*.125;
 float g=1./(4.*(nl*(1.-k)+k)*(nv*(1.-k)+k));
 vec3 F0=mix(vec3(.04),rgb,m);
 vec3 F=F0+(1.-F0)*pow(1.-sat(dot(h,v)),5.);
 return ((1.-F)*(1.-m)*rgb*.31831+D*g*F)*nl;
}
void main(){
 float kind=attr.y;
 if(pass==1 && dot(vec4(P,1.),section)<.018)discard;
 vec2 screen=gl_FragCoord.xy/max(frame,vec2(1));
 vec3 v=normalize(eye-P);
 if(kind>6.5){
   float d=length(N.xy);
   float w=kind>7.5?abs(N.y):d;
   float t=kind>7.5?(.86*exp(-w*w*335.)+.32*exp(-w*w*17.)+.10*exp(-w*w*3.5)):
     (exp(-w*w*6.)*.42+exp(-w*9.)*.92);
   gl_FragColor=vec4(C.rgb*attr.z*t,1.);return;
 }
 if(kind>.5&&kind<1.5){gl_FragColor=vec4(C.rgb*attr.z,1);return;}
 if(kind>2.5&&kind<3.5){
   vec3 col=cosmos(-v);
   if(zone>1.5&&zone<2.5){
     col=col*vec3(.3,1.3,.86)+vec3(.005,.045,.037);
     float curtains=noise(vec2(atan(v.z,v.x)*13.,v.y*1.3));
     col+=vec3(.023,.34,.19)*curtains*exp(-abs(v.y+.47+.11*sin(6.*v.x+curtains))*6.);
   }
   if(zone>3.5){
     vec3 star=normalize(vec3(.95,.23,-.36));
     float arc=length(v-star)-.35;
     col=col*vec3(.79,.53,.96)+vec3(.019,.003,.053);
     col+=vec3(.5,.22,1.)*.31*exp(-abs(arc)*57.);
     col+=vec3(.12,.52,.87)*.14*exp(-abs(v.y-.11*sin(v.x*5.))*11.);
     col+=vec3(.35,.22,.11)*dawn;
   }else if(zone>2.5){
     vec3 u=-v; float arc=length(u.yz-vec2(-.12,.12))-.57;
     col=col*vec3(.87,.27,.38)+vec3(.034,.003,.034);
     if(u.x>0.){
       col+=vec3(1.,.15,.016)*exp(-abs(arc)*41.)*.321;
       col+=vec3(1.,.45,.065)*(.072*dawn+.008)/(.006+dot(u.yz-vec2(.15,.02),u.yz-vec2(.15,.02)));
     }
   }
   if(aerial)col=.025*col+vec3(.0016,.004,.009)+vec3(.003,.008,.014)*smoothstep(-.45,.25,v.z);
   gl_FragColor=vec4(film(col),1);return;
 }
 if(kind>5.5){
   vec2 u=(P.zy-vec2(-1.92,5.67))/3.11;
   float r=length(u),ang=atan(u.y,u.x);
   if(r>1.001)discard;
   float blade=fract(ang*1.909859+1.7*r+.23*r*r-1.45*dawn);
   vec3 panel=mix(vec3(.007,.012,.024),vec3(.023,.036,.058),blade)*(.46+.54*r);
   panel*=.48+.52*smoothstep(0.,.02,blade);
   float edge=abs(length(u+vec2(.067,.016))-.95);
   panel+=vec3(1.,.292,.035)*(exp(-edge*14.)*.48+exp(-edge*165.)*4.)*smoothstep(.16,.87,u.x);
   panel*=.71+.22*noise(u*362.);
   float gap=smoothstep(0.,1.,dawn)*(1.09-.065*cos(ang*12.+dawn*4.));
   if(dawn>.01&&dawn<.99)panel+=vec3(1,.5,.09)*.42*exp(-abs(gap-r)*52.);
   if(r<gap){
     float dist=length(u-vec2(.14,-.025));
     vec3 view=cosmos(normalize(vec3(1.,u.y*.62+.19,u.x*.66)));
     panel=view+vec3(1.,.39,.089)*(.052/(.002+dist*dist))+vec3(3.)*exp(-dist*54.);
   }
   gl_FragColor=vec4(film(panel),1);return;
 }
 vec3 n=normalize(N);if(dot(n,v)<0.)n=-n;
 vec3 rr=reflect(-v,n);
 if(kind>4.5){gl_FragColor=vec4(vec3(.36,.86,1.)+env(rr)*.32,.21+.51*pow(1.-sat(dot(n,v)),3.));return;}
 if(kind>3.5){
   vec3 envRef=film(.8*env(rr)+.45*cosmos(rr));
   vec3 mirror=mirrored&&distance(P,reflectAt)<1.04 ? texture2D(mirrorMap,screen).rgb : envRef;
   gl_FragColor=vec4(mix(mirror,envRef,.13)*vec3(.84,.94,1.)+vec3(.037,.093,.133),1.);return;
 }
 float m=C.a,rough=attr.x;
 vec3 base=C.rgb*C.rgb;
 vec2 surf=abs(n.y)>.65?P.xz:(abs(n.x)>.65?P.zy:P.xy);
 float brushed=noise(surf*vec2(38.,581.))-.5;
 if(m>.5){rough=clamp(rough+.135*brushed,.17,.73);base*=.94+.16*brushed;}
 if(kind<.5&&m<.3)base*=.93+.09*noise(surf*15.);
 float grain=hash(floor((P.xz+P.yy)*520.));
 if(kind>1.5){
   float t=noise(P.xz*3.)*.21+noise(P.xz*27.)*.095+grain*.063;
   rough+=t*.57-.07;base*=.54+t;
   base*=.96+.12*noise(P.xz*vec2(4.,252.));
   vec2 s=abs(fract(vec2((abs(P.x)-1.55)/1.50,P.z/1.4))-.5);
   base+=.018*smoothstep(.482,.496,max(s.x,s.y));
 }else base*=.96+.08*grain;
 vec3 dir=normalize(vec3(1.,.46,-.11));
 float sun=castShadow(n);
 vec2 crossP=P.yz+(8.25-P.x)*dir.yz-vec2(5.67,-1.92);
 float aperture=(1.-smoothstep(2.8,3.42,length(crossP)))*dawn;
 float ao=.38+.62*smoothstep(0.,.87,abs(P.y));
 if(kind>1.5)ao=.95;
 if(pass==1){
    vec3 lit=base*(.29+.46*max(0.,n.y))+.28*mix(vec3(.023),base,m)*env(rr);
    gl_FragColor=vec4(film(lit),1);return;
 }
 vec3 c=base*vec3(.105,.173,.282)*(.72+n.y*.31)*ao*(1.-m*.76);
 c+=mix(vec3(.035),base,m)*env(rr)*(.235+.21*(1.-rough));
 c+=brdf(n,v,dir,base,m,rough)*mix(vec3(.58,.69,.94),vec3(3.6,2.12,.98),dawn)*(.16+.84*sun);
 c+=brdf(n,v,dir,base,m,rough)*vec3(3.9,2.2,.88)*aperture*sun;
 c+=brdf(n,v,normalize(vec3(-.56,.76,.41)),base,m,rough)*vec3(.59,.90,1.49);
 c+=brdf(n,v,normalize(vec3(.12,.55,-.87)),base,m,rough)*vec3(.80,.50,.25);
 vec3 dp=P-impact;
 if(zone>1.5&&zone<3.5){
    vec3 dr=P-redHit.xyz,db=P-blueHit.xyz;
    c+=vec3(1.,.042,.018)*redHit.w*.14/(.035+dot(dr,dr));
    c+=vec3(.014,.34,1.)*blueHit.w*.18/(.035+dot(db,db));
 }
 if(zone>1.5&&zone<2.5){
    c+=vec3(.026,.19,.139)*base*(.41+max(0.,n.y));
    c+=vec3(.05,.35,.21)*.038/(.05+abs(abs(P.z)-5.83));
    c+=vec3(.016,.069,.07)*sat(length(P-eye)*.063)*(1.-dawn)*(aerial?0.:.64);
 }else if(zone>3.5){
   c+=base*vec3(.147,.113,.23);
   c+=vec3(.21,.08,.4)/(.9+abs(abs(P.z)-1.22)*3.+abs(P.y)*3.);
   c+=base*vec3(.11,.07,.035)*dawn;
 }else if(zone>2.5){
    c+=vec3(.27,.073,.123)*base;
    c+=mix(vec3(.095,.001,.015),vec3(.005,.04,.157),smoothstep(-1.,1.,P.z))/(.72+abs(abs(P.z)-3.55)+.28*abs(P.x+3.6));
 }
 if(zone<.5){
   c+=base*vec3(.045,.103,.128)+vec3(.018,.12,.16)/(.4+abs(abs(P.z)-5.85)+abs(P.y-.84));
   c+=vec3(1.,.38,.055)*.08/(.02+dot(dp,dp));
   c+=vec3(.03,.21,.17)*dawn/(.22+abs(P.x-5.14)+abs(abs(P.z)-1.24));
 }
 if(zone>.5&&zone<1.5){
 c+=vec3(1.,.38,.055)*.055/(.016+dot(dp,dp));
 vec3 b=P-vec3(clamp(P.x,-7.6,-2.),1.4,0.);
 c+=vec3(1.,.37,.045)*.043/(.065+dot(b,b));
 vec3 focus=vec3(P.x+5.,max(0.,abs(P.y-2.3)-.9),P.z);
 c+=vec3(.049,.014,.002)/(.14+dot(focus,focus));
 }
 vec3 wall=vec3(mod(P.x+10.17+1.53,3.06)-1.53,P.y-2.42,abs(P.z)-6.46);
 c+=vec3(1.,.45,.126)*(.035+.37*base)/(.17+dot(wall,wall));
 if(kind>1.5&&abs(P.y)<.03){
   vec2 q=P.xz;
   float nearBase=min(length(q-vec2(5.2,0.)),length(q-vec2(5.2,3.)));
   float nearRail=length(max(vec2(0),abs(q-vec2(-5.,.56))-vec2(.57,1.09)));
   float nearLamp=length(max(vec2(0),abs(q-vec2(-8.44,0.))-vec2(.59,.74)));
   float shade=min(min(nearLamp,nearRail),max(0.,nearBase-.42));
   shade=min(shade,max(0.,length(q-vec2(2.28,-3.52))-.39));
   shade=min(shade,length(max(vec2(0.),abs(q+vec2(2.,0.))-vec2(.43,.84))));
   shade=min(shade,6.73-abs(P.z));
   if(zone<.5)shade=min(length(q-vec2(-2.,1.55))-.73,length(q-vec2(-6.2,-1.12))-.31);
   if(zone>3.5)shade=min(5.4-abs(P.z),length(q-vec2(-8.75,0.))-.67);
   else if(zone>1.5)shade=min(6.73-abs(P.z),zone<2.5?length(q-vec2(-3.5,-2.3))-1.1:length(vec2(P.x+3.6,abs(P.z)-3.55))-.66);
   c*=.22+.78*smoothstep(.0,.72,shade);
   if(polished){
     vec2 uv=screen+vec2(.0019,.0037)*(noise(P.xz*55.)-.5);
     vec3 col=vec3(0.);
     float blur=.0023+.009*rough;
     for(int i=0;i<12;i++){
        float a=float(i)*2.3999;
        vec2 offset=vec2(cos(a)*.64,sin(a))*blur*sqrt(float(i)+.25);
        vec3 tex=texture2D(deckMap,uv+offset).rgb;
        col+=tex*tex;
     }
     float fresnel=pow(1.-sat(dot(n,v)),3.);
     c=mix(c,col/12.,(.12+.32*fresnel)*(.54+.46*noise(P.xz*4.)));
   }
 }
 float wet=exp(-abs(abs(P.z)-6.43)*4.)*sat(1.-abs(P.y)/.15);
 c+=vec3(.155,.08,.03)*wet;
 if(P.y<0.)c=mix(c,vec3(.007,.04,.075),sat(-.15*P.y));
 c+=vec3(.012,.024,.046)*sat(length(P-eye)*.021);
 if(zone<3.5 && dawn>.03 && P.x> -10.){
    vec3 ray=P-eye;
    float sunbeam=0.;
    for(int j=0;j<7;j++){
        vec3 s=eye+ray*((float(j)+.5)/7.);
        vec2 at=s.yz+(8.23-s.x)*dir.yz/dir.x-vec2(5.67,-1.92);
        float mask=1.-smoothstep(2.65,3.19,length(at)/max(.025,dawn));
        sunbeam+=mask*(.46+.54*noise(at*vec2(1.7,3.6)))*sat((s.x+9.)*.12);
    }
    c+=vec3(1.,.48,.14)*sunbeam*.00145*min(20.,length(ray));
 }
 if(!aerial){
    float w=smoothstep(3.2,7.5,abs(P.z));
    c*=1.-w*.28;
    c*=1.-.28*smoothstep(.30,.74,length(screen-.5));
 }
 gl_FragColor=vec4(film(c),1.);
}
)GLSL";
}
