// GLSL for the classroom renderer.
#pragma once

static const char* GL_HEAD = "#version 330 core\n";

static const char* FULLSCREEN_VS = R"(#version 330 core
out vec2 uv; void main(){ uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(uv*2.0-1.0,0.0,1.0); })";

// ---------------------------------------------------------------- noise and sky
static const char* GL_NOISE = R"(
float h21(vec2 p){ vec3 q=fract(vec3(p.xyx)*0.1031); q+=dot(q,q.yzx+33.33); return fract((q.x+q.y)*q.z); }
float vn(vec2 x){ vec2 i=floor(x),f=fract(x); f=f*f*(3.0-2.0*f); return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y); }
float fbm2(vec2 p){ float a=0.5,s=0.0; for(int i=0;i<5;i++){ s+=a*vn(p); p=mat2(1.6,1.2,-1.2,1.6)*p+3.1; a*=0.5; } return s; }
)";

static const char* GL_SKY = R"(
uniform vec3 sunDir,sunCol,skyTop,skyLow; uniform float cloud,night,skyTime;
vec3 skyColor(vec3 d,bool disc){
  float y=max(d.y,0.0); vec3 c=mix(skyLow,skyTop,pow(y,0.45));
  float m=max(dot(d,sunDir),0.0); vec3 sc=sunCol/max(max(sunCol.r,sunCol.g),max(sunCol.b,1e-3));
  float up=clamp(length(sunCol)*0.12,0.0,1.0);
  c+=sc*up*(0.55*pow(m,8.0)+1.6*pow(m,90.0))*(1.0-0.9*cloud);
  if(d.y>0.005){
    vec2 q=d.xz/(d.y+0.12)*1.1+vec2(skyTime*0.006,0.0); float f=fbm2(q*1.6);
    float k=smoothstep(0.58-0.42*cloud,0.80-0.30*cloud,f)*smoothstep(0.0,0.18,d.y);
    vec3 cc=mix(skyLow*1.15+sc*up*0.9,skyLow*0.55,smoothstep(0.5,0.95,f)*0.6+0.5*cloud);
    c=mix(c,cc,k*0.88);
    if(night>0.0){ vec2 g=d.xz/(d.y+0.4)*90.0; float s=h21(floor(g)); c+=night*(1.0-k)*step(0.985,s)*vec3(0.9,0.95,1.1)*0.5*smoothstep(0.35,0.0,length(fract(g)-0.5)); }
  }
  if(disc) c+=sunCol*(1.0-cloud)*smoothstep(0.99955,0.9998,m)*(night>0.5?3.0:6.0);
  if(d.y<0.0) c=mix(c,skyLow*vec3(0.28,0.34,0.20),smoothstep(0.0,-0.05,d.y));
  return c;
}
)";

static const char* SKY_FS = R"(
in vec2 uv; out vec4 o; uniform mat4 inv; void main(){ vec4 q=inv*vec4(uv*2.0-1.0,1,1); o=vec4(skyColor(normalize(q.xyz/q.w),true),1); })";

// ---------------------------------------------------------------- direct and bounced light
static const char* GL_LIGHT = R"(
uniform sampler2DShadow sunMap; uniform sampler2D topMap; uniform mat4 sunM,topM;
uniform sampler3D shR,shG,shB; uniform vec3 roomMin,roomMax; uniform float giOn;
const int NL=16; uniform int nLamp; uniform vec4 lampP[NL],lampC[NL],lampS[NL];   // position+omni flag, colour, half size x and z
uniform float topY,zoneX;      // zoneX: the wall between classroom and corridor, lamps do not shine through it
vec2 vog(int i,int n,float a){ float r=sqrt((float(i)+0.5)/float(n)), t=float(i)*2.39996+a; return r*vec2(cos(t),sin(t)); }
float sunVis(vec3 p,vec3 n,int taps,float rad){
  vec3 q=(sunM*vec4(p+n*0.012,1)).xyz*0.5+0.5; if(any(lessThan(q,vec3(0)))||any(greaterThan(q,vec3(1)))) return 1.0;
  float s=0.0; for(int i=0;i<taps;i++) s+=texture(sunMap,vec3(q.xy+vog(i,taps,0.4)*rad,q.z-0.0004)); return s/float(taps);
}
// One depth map seen from the ceiling stands in for the large overhead lamps. The
// further an object is above the surface, the wider and softer its shadow.
float topVis(vec3 p,vec3 n,int taps){
  if(p.y>topY-0.05) return 1.0;
  vec3 q=(topM*vec4(p+n*0.02,1)).xyz*0.5+0.5; if(any(lessThan(q.xy,vec2(0)))||any(greaterThan(q.xy,vec2(1)))) return 1.0; float zr=q.z-0.004, b=0.0,c=0.0;
  for(int i=0;i<8;i++){ float d=texture(topMap,q.xy+vog(i,8,1.1)*0.028).r; if(d<zr){ b+=d; c+=1.0; } }
  if(c<0.5) return 1.0; b/=c; float gap=(zr-b)*topY, rad=clamp(gap*0.055,0.0022,0.042);
  float s=0.0; for(int i=0;i<taps;i++) s+=step(zr,texture(topMap,q.xy+vog(i,taps,0.7)*rad).r); return s/float(taps);
}
vec3 bounce(vec3 p,vec3 n){
  if(giOn<0.5) return vec3(0.12); vec3 c=clamp((p+n*0.12-roomMin)/(roomMax-roomMin),0.0,1.0); vec3 sz=vec3(textureSize(shR,0)); c=(c*(sz-1.0)+0.5)/sz;
  vec4 a=texture(shR,c),b=texture(shG,c),d=texture(shB,c); vec4 q=vec4(1.0,n); return max(vec3(dot(a,q),dot(b,q),dot(d,q)),0.08*vec3(a.x,b.x,d.x));
}
vec3 lampDiffuse(vec3 p,vec3 n){
  vec3 s=vec3(0); for(int i=0;i<nLamp;i++){ if((lampP[i].x<zoneX)!=(p.x<zoneX)) continue; vec2 h=lampS[i].xy; vec3 l=lampP[i].xyz; l.xz+=clamp(p.xz-l.xz,-h,h)*0.6; l-=p; float d2=dot(l,l), d=sqrt(d2); l/=d;
    float cs=lampP[i].w>0.5?0.6:max(l.y,0.0), w=(dot(n,l)+0.15)/1.15; s+=lampC[i].rgb*max(w,0.0)*cs/(d2+0.25); } return s;
}
)";

static const char* PROXY_VS = R"(#version 330 core
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in vec4 c; uniform mat4 VP; out vec3 wp,wn; out vec4 col;
void main(){ wp=p; wn=n; col=c; gl_Position=VP*vec4(p,1); })";
// Simplified scene used to gather bounced light and reflections. col.a > 1 marks lamps.
static const char* PROXY_FS = R"(
in vec3 wp,wn; in vec4 col; out vec4 o; uniform vec3 eye; uniform float showLamps;
void main(){ vec3 n=normalize(wn); if(dot(n,eye-wp)<0.0){ o=vec4(bounce((roomMin+roomMax)*0.5,vec3(0,1,0))*0.5*col.rgb,1); return; }
  vec3 e=bounce(wp,n)+lampDiffuse(wp,n)*topVis(wp,n,4); float nl=dot(n,sunDir); if(nl>0.0) e+=sunCol*nl*sunVis(wp,n,4,0.0015);
  vec3 c=col.rgb*e; if(col.a>1.5) c=showLamps*col.rgb*(col.a-1.0); o=vec4(min(c,vec3(60.0)),1); })";

static const char* SH_FS = R"(#version 330 core
layout(location=0) out vec4 r; layout(location=1) out vec4 g; layout(location=2) out vec4 b; uniform sampler2D atlas; uniform sampler3D pR,pG,pB; uniform int slice,res,nx,ny; uniform float keep;
vec3 dir(int f,vec2 t){ if(f==0) return vec3(1,-t.y,-t.x); if(f==1) return vec3(-1,-t.y,t.x); if(f==2) return vec3(t.x,1,t.y); if(f==3) return vec3(t.x,-1,-t.y); if(f==4) return vec3(t.x,-t.y,1); return vec3(-t.x,-t.y,-1); }
void main(){ ivec2 c=ivec2(gl_FragCoord.xy); int id=c.y*nx+c.x, cols=textureSize(atlas,0).x/(res*6); ivec2 base=ivec2((id%cols)*res*6,(id/cols)*res);
  vec3 a=vec3(0),X=vec3(0),Y=vec3(0),Z=vec3(0); float w=0.0;
  for(int f=0;f<6;f++)for(int y=0;y<res;y++)for(int x=0;x<res;x++){ vec2 t=(vec2(x,y)+0.5)/float(res)*2.0-1.0; float l=1.0+dot(t,t), k=1.0/(l*sqrt(l)); vec3 d=dir(f,t)/sqrt(l); vec3 s=texelFetch(atlas,base+ivec2(f*res+x,y),0).rgb*k; a+=s; X+=s*d.x; Y+=s*d.y; Z+=s*d.z; w+=k; }
  a/=w; X*=2.0/w; Y*=2.0/w; Z*=2.0/w; ivec3 q=ivec3(c,slice);
  r=mix(vec4(a.r,X.r,Y.r,Z.r),texelFetch(pR,q,0),keep); g=mix(vec4(a.g,X.g,Y.g,Z.g),texelFetch(pG,q,0),keep); b=mix(vec4(a.b,X.b,Y.b,Z.b),texelFetch(pB,q,0),keep); })";

// ---------------------------------------------------------------- the visible scene
static const char* SCENE_VS = R"(#version 330 core
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in vec2 t; uniform mat4 M,VP; uniform vec4 clip; out vec3 wp,wn; out vec2 uv; out float gl_ClipDistance[1];
void main(){ vec4 w=M*vec4(p,1); wp=w.xyz; wn=mat3(M)*n; uv=t; gl_ClipDistance[0]=dot(w,clip); gl_Position=VP*w; })";
static const char* DEPTH_VS = "#version 330 core\nlayout(location=0) in vec3 p; uniform mat4 M,VP; void main(){ gl_Position=VP*M*vec4(p,1); }";
static const char* DEPTH_FS = "#version 330 core\nvoid main(){}";

static const char* SCENE_FS = R"(
in vec3 wp,wn; in vec2 uv; out vec4 o;
uniform vec3 eye,tint,emit; uniform float rough,metal,uvs,bump,alpha,trans,coat,detail; uniform int layer,decalMode; uniform sampler2DArray texA,texN; uniform sampler2D decal,aoMap,mirror; uniform samplerCube env; uniform vec3 envPos; uniform vec2 res; uniform float useAO,useMirror,outside,hover;
float D(float nh,float a){ float a2=a*a,d=nh*nh*(a2-1.0)+1.0; return a2/(3.14159*d*d); }
float G(float nl,float nv,float r){ float k=(r+1.0)*(r+1.0)/8.0; return 0.25/((nl*(1.0-k)+k)*(nv*(1.0-k)+k)); }
vec3 envB(vec3 f0,float r,float nv){ vec4 c=r*vec4(-1,-0.0275,-0.572,0.022)+vec4(1,0.0425,1.04,-0.04); float a=min(c.x*c.x,exp2(-9.28*nv))*c.x+c.y; vec2 ab=vec2(-1.04,1.04)*a+c.zw; return f0*ab.x+ab.y; }
vec3 boxEnv(vec3 p,vec3 r,float lod){ vec3 a=(roomMax+0.15-p)/r,b=(roomMin-0.15-p)/r,m=max(a,b); float t=min(min(m.x,m.y),m.z); return textureLod(env,p+r*max(t,0.0)-envPos,lod).rgb; }
void main(){
  vec3 V=normalize(eye-wp), Ng=normalize(wn); if(dot(Ng,V)<0.0) Ng=-Ng; vec3 N=Ng; vec3 c=tint; float r=rough, cav=1.0, ink=1.0;
  if(layer>=0){
    vec3 q=vec3(uv*uvs,layer); vec4 a=texture(texA,q), m=texture(texN,q); c*=a.rgb*2.0; r=clamp(r*m.b*2.0,0.04,1.0); cav=m.a;
    vec3 dx=dFdx(wp),dy=dFdy(wp); vec2 ux=dFdx(uv),uy=dFdy(uv); vec3 py=cross(dy,Ng),px=cross(Ng,dx); vec3 T=py*ux.x+px*uy.x, B=py*ux.y+px*uy.y; float s=1.0/sqrt(max(max(dot(T,T),dot(B,B)),1e-12));
    vec2 k=(m.rg*2.0-1.0)*bump; N=normalize(Ng+(T*k.x+B*k.y)*s);
  }
  if(decalMode>0){ vec4 d=texture(decal,uv); d.rgb=pow(d.rgb,vec3(2.2));
    if(decalMode==1) c=mix(c,d.rgb*tint,d.a);
    else if(decalMode==2){ float g=h21(floor(uv*vec2(2400,1200)))*0.55+vn(uv*vec2(900,450))*0.65; float far=smoothstep(0.0008,0.0035,fwidth(uv.x)), k=clamp(d.a*(1.0+1.6*far),0.0,1.0); c=mix(c,d.rgb,k*mix(clamp(g*1.25,0.0,1.0),0.92,far)); }      // chalk
    else if(decalMode==3){ o=vec4(d.rgb*emit,1); return; }                                                                                      // glowing screen
    else if(decalMode==5){ c=d.rgb; ink=clamp(d.a*(1.0+1.4*smoothstep(0.0008,0.0035,fwidth(uv.x))),0.0,1.0); }                                                                                                 // marker on a white board
    else if(decalMode==4){ if(d.a<0.35) discard; c=d.rgb*tint; } }
  if(max(emit.r,max(emit.g,emit.b))>0.0&&decalMode!=3&&trans<=0.0){ o=vec4(emit*(0.75+0.25*dot(Ng,V)),1); return; }
  float ao=1.0; if(useAO>0.5) ao=texture(aoMap,gl_FragCoord.xy/res).r; ao*=cav;
  float nv=max(dot(N,V),1e-3); vec3 f0=mix(vec3(0.04),c,metal), kd=c*(1.0-metal); float al=max(r*r,0.0025);
  float tv=outside>0.5?1.0:topVis(wp,Ng,12);
  vec3 E=outside>0.5?mix(skyLow*0.45,skyTop*0.75+skyLow*0.35,N.y*0.5+0.5):bounce(wp,N)*ao; vec3 spec=vec3(0);
  if(outside<0.5){ E+=lampDiffuse(wp,N)*mix(0.10,1.0,tv)*mix(0.6,1.0,ao);
    vec3 R=reflect(-V,N); for(int i=0;i<nLamp;i++){ if((lampP[i].x<zoneX)!=(wp.x<zoneX)) continue; vec3 L=lampP[i].xyz-wp; float t=R.y>0.01?clamp((lampP[i].y-wp.y)/R.y,0.0,12.0):0.0; vec3 hit=R*t; vec2 h=lampS[i].xy; if(R.y>0.01) L.xz+=clamp(hit.xz-L.xz,-h,h); float d=length(L); L/=d; vec3 H=normalize(L+V); float nl=max(dot(N,L),0.0); float an=clamp(al+(h.x+h.y)*0.12/d,0.0,1.0);
      spec+=lampC[i].rgb*(D(max(dot(N,H),0.0),an)*G(nl,nv,r)*nl/(d*d+0.25))*(f0+(1.0-f0)*pow(1.0-max(dot(V,H),0.0),5.0))*3.14159*(lampP[i].w>0.5?0.6:max(L.y,0.0))*(al*al)/(an*an)*tv*mix(1.0,4.0,smoothstep(0.5,0.1,r)); } }
  float nl=dot(N,sunDir), vis=0.0; if(dot(Ng,sunDir)>0.0||trans>0.0) vis=sunVis(wp,Ng,outside>0.5?4:16,0.0011);
  if(nl>0.0&&dot(Ng,sunDir)>0.0){ E+=sunCol*nl*vis; vec3 H=normalize(sunDir+V); spec+=sunCol*vis*nl*D(max(dot(N,H),0.0),max(al,0.006))*G(nl,nv,r)*(f0+(1.0-f0)*pow(1.0-max(dot(V,H),0.0),5.0))*3.14159; }
  vec3 col=kd*E+min(spec,vec3(30.0));
  if(trans>0.0) col+=c*trans*(sunCol*max(-dot(Ng,sunDir),0.0)*sunVis(wp,-Ng,8,0.002)*0.5+(outside>0.5?skyLow*0.2:bounce(wp,-Ng)*0.7))+emit*c;
  if(outside<0.5){
    vec3 R=reflect(-V,N); vec3 Rr=normalize(mix(R,N,al*0.5)); float oc=clamp(pow(nv+ao,exp2(-16.0*r-1.0))-1.0+ao,0.0,1.0);
    vec3 e=boxEnv(wp,Rr,sqrt(r)*6.0); vec3 fb=envB(f0,r,nv);
    if(useMirror>0.5){ vec2 s=gl_FragCoord.xy/res+N.xz*0.035; vec3 m=textureLod(mirror,s,clamp(r*7.0,0.0,5.0)).rgb; e=mix(e,m,clamp(1.25-r*1.2,0.0,1.0)); }
    col+=e*fb*oc; if(coat>0.0){ float f=0.04+0.96*pow(1.0-max(dot(Ng,V),0.0),5.0); vec3 C=boxEnv(wp,reflect(-V,Ng),1.2); col=mix(col,C,f*coat*ao); } }
  if(outside>0.5){ float d=length(wp-eye); col=mix(col,skyLow*0.9,1.0-exp(-max(d-12.0,0.0)*0.006)); }
  float a=alpha; if(decalMode==5) a=ink; else if(alpha<0.99){ float f=0.04+0.96*pow(1.0-nv,5.0); vec3 e=boxEnv(wp,reflect(-V,N),0.5); col=c*0.02+e*f+min(spec,vec3(6.0)); a=clamp(alpha+f*0.8,0.0,1.0); col/=max(a,0.05); }
  col+=hover*vec3(0.10,0.085,0.04)*(0.6+0.4*pow(1.0-nv,2.0));
  o=vec4(col,a);
})";

// ---------------------------------------------------------------- screen effects
static const char* AO_FS = R"(#version 330 core
in vec2 uv; out float o; uniform sampler2D dep; uniform mat4 P,iP; uniform vec2 res;
vec3 pos(vec2 u){ vec4 q=iP*vec4(vec3(u,textureLod(dep,u,0.0).r)*2.0-1.0,1); return q.xyz/q.w; }
void main(){ float z=texture(dep,uv).r; if(z>=1.0){ o=1.0; return; } vec3 p=pos(uv); vec2 e=1.0/res;
  vec3 a=pos(uv+vec2(e.x,0))-p,b=p-pos(uv-vec2(e.x,0)),c=pos(uv+vec2(0,e.y))-p,d=p-pos(uv-vec2(0,e.y)); vec3 n=normalize(cross(abs(a.z)<abs(b.z)?a:b,abs(c.z)<abs(d.z)?c:d));
  float j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(0.06711056,0.00583715))))*6.2832, s=0.0, R=0.42; float sc=R*P[1][1]*0.5/max(-p.z,0.3);
  for(int i=0;i<18;i++){ float k=(float(i)+0.5)/18.0, t=float(i)*2.39996+j; vec2 q=uv+vec2(cos(t)*res.y/res.x,sin(t))*sc*k*k; vec3 v=pos(q)-p; float l=length(v); s+=max(dot(n,v/max(l,1e-4))-0.10,0.0)*smoothstep(R,R*0.15,l); }
  o=clamp(1.0-s/18.0*2.1,0.0,1.0); o*=o; })";
static const char* AOBLUR_FS = R"(#version 330 core
in vec2 uv; out float o; uniform sampler2D ao,dep; uniform vec2 res; float lz(float z){ return 0.06/(1.0-z+1e-6); }
void main(){ float c=lz(texture(dep,uv).r),s=0.0,w=0.0; for(int x=-2;x<=2;x++)for(int y=-2;y<=2;y++){ vec2 q=uv+vec2(x,y)/res; float k=exp(-abs(lz(texture(dep,q).r)-c)*14.0/max(c,0.5)); s+=texture(ao,q).r*k; w+=k; } o=s/w; })";
static const char* VOL_FS = R"(
in vec2 uv; out vec4 o; uniform sampler2D dep; uniform mat4 inv; uniform vec3 eye; uniform float dens,frame;
void main(){ float z=texture(dep,uv).r; vec4 q=inv*vec4(vec3(uv,z)*2.0-1.0,1); vec3 p=q.xyz/q.w, d=p-eye; float L=length(d); d/=L;
  vec3 a=(roomMin-0.2-eye)/d,b=(roomMax+0.2-eye)/d,lo=min(a,b),hi=max(a,b); float t0=max(max(lo.x,lo.y),max(lo.z,0.0)),t1=min(min(hi.x,hi.y),min(hi.z,L)); if(t1<=t0){ o=vec4(0); return; }
  float j=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(0.06711056,0.00583715)))), st=(t1-t0)/40.0, s=0.0;
  for(int i=0;i<40;i++){ vec3 w=eye+d*(t0+st*(float(i)+j)); vec3 m=(sunM*vec4(w,1)).xyz*0.5+0.5; float v=texture(sunMap,vec3(m.xy,m.z-0.0005)); s+=v*(0.65+0.7*vn(w.xz*1.4+vec2(w.y*1.7,skyTime*0.05))); }
  float c=dot(d,sunDir), g=0.62, ph=(1.0-g*g)/pow(1.0+g*g-2.0*g*c,1.5)*0.25+0.10; o=vec4(sunCol*s*st*dens*ph,1); })";
static const char* DUST_VS = R"(
layout(location=0) in vec4 p; uniform mat4 VP; uniform vec3 eye; uniform float px; out vec3 c;
void main(){ vec3 s=roomMax-roomMin; vec3 w=roomMin+fract(p.xyz+vec3(sin(skyTime*0.05+p.w*40.0)*0.03,-skyTime*0.0025*(0.4+p.w),cos(skyTime*0.04+p.w*70.0)*0.03))*s; vec3 m=(sunM*vec4(w,1)).xyz*0.5+0.5; float v=texture(sunMap,vec3(m.xy,m.z-0.0005)); float d=length(w-eye);
 gl_Position=VP*vec4(w,1); gl_PointSize=clamp(px*(0.0016+0.0022*p.w)/d,1.0,7.0); c=sunCol*v*0.10*(0.4+p.w)*smoothstep(0.25,0.8,d)*(0.6+0.4*sin(skyTime*(0.6+p.w)+p.x*50.0)); })";
static const char* DUST_FS = "#version 330 core\nin vec3 c; out vec4 o; void main(){ float r=length(gl_PointCoord*2.0-1.0); o=vec4(c*smoothstep(1.0,0.2,r),1); }";
static const char* RAIN_VS = R"(#version 330 core
layout(location=0) in vec4 p; uniform mat4 VP; uniform float t; uniform vec3 org; out float a; void main(){ int e=gl_VertexID&1; float y=fract(p.y-t*(1.1+p.w*0.4)); vec3 w=org+vec3(p.x*16.0,y*11.0-2.0,(p.z-0.5)*34.0); w.y+=float(e)*0.34; a=0.16+0.16*p.w; gl_Position=VP*vec4(w,1); })";
static const char* RAIN_FS = "#version 330 core\nin float a; out vec4 o; uniform vec3 c; void main(){ o=vec4(c,a); }";
// Averages the samples of each pixel with bright ones weighted down, so thin bright
// edges against dark ones stay smooth after tone mapping.
static const char* RESOLVE_FS = R"(#version 330 core
out vec4 o; uniform sampler2DMS t; uniform int n; void main(){ ivec2 p=ivec2(gl_FragCoord.xy); vec3 s=vec3(0); float w=0.0; for(int i=0;i<n;i++){ vec3 c=texelFetch(t,p,i).rgb; float k=1.0/(1.0+max(c.r,max(c.g,c.b))*1.6); s+=c*k; w+=k; } o=vec4(s/w,1); })";
static const char* DOWN_FS = R"(#version 330 core
in vec2 uv; out vec4 o; uniform sampler2D t; uniform vec2 px; uniform float cut; vec3 s(vec2 d){ vec3 c=min(texture(t,uv+d*px).rgb,vec3(24.0)); return cut>0.5?c*smoothstep(1.0,3.2,max(c.r,max(c.g,c.b))):c; }
void main(){ o=vec4(s(vec2(0))*0.25+(s(vec2(1,1))+s(vec2(-1,1))+s(vec2(1,-1))+s(vec2(-1,-1)))*0.125+(s(vec2(2,0))+s(vec2(-2,0))+s(vec2(0,2))+s(vec2(0,-2)))*0.0625,1); })";
static const char* UP_FS = "#version 330 core\nin vec2 uv; out vec4 o; uniform sampler2D t; uniform vec2 px; void main(){ vec3 s=vec3(0); for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++) s+=texture(t,uv+vec2(x,y)*px).rgb*float((2-abs(x))*(2-abs(y))); o=vec4(s/16.0,1); }";
static const char* EXPO_FS = R"(#version 330 core
out vec4 o; uniform sampler2D t,last; uniform float k,first; void main(){ float s=0.0,w=0.0; for(int y=0;y<24;y++)for(int x=0;x<40;x++){ vec2 u=(vec2(x,y)+0.5)/vec2(40,24); float l=dot(textureLod(t,u,2.0).rgb,vec3(0.2126,0.7152,0.0722)); vec2 c=u-0.5; float g=exp(-dot(c,c)*3.0); s+=log(clamp(l,0.02,2.5))*g; w+=g; }
 float a=exp(s/w), e=clamp(0.30/pow(a,0.72),0.35,4.5); float p=texelFetch(last,ivec2(0),0).r; o=vec4(first>0.5?e:mix(p,e,k)); })";
static const char* FINAL_FS = R"(
in vec2 uv; out vec4 o; uniform sampler2D t,bloom,vol,expo; uniform float ev,bloomK,time,vig,sat; uniform vec3 wb; uniform vec2 res;
vec3 aces(vec3 x){ x=mat3(0.59719,0.07600,0.02840,0.35458,0.90834,0.13383,0.04823,0.01566,0.83777)*x; x=(x*(x+0.0245786)-0.000090537)/(x*(0.983729*x+0.4329510)+0.238081); return clamp(mat3(1.60475,-0.10208,-0.00327,-0.53108,1.10813,-0.07276,-0.07367,-0.00605,1.07602)*x,0.0,1.0); }
void main(){ vec2 c=uv-0.5; vec3 x=texture(t,uv).rgb; vec3 v=vec3(0); vec2 p=1.0/vec2(textureSize(vol,0)); for(int i=0;i<12;i++){ float a=float(i)*2.39996; v+=texture(vol,uv+p*sqrt(float(i)+0.5)*1.1*vec2(cos(a),sin(a))).rgb; } x+=v/12.0;
 x=mix(x,texture(bloom,uv).rgb,bloomK); x*=wb*texelFetch(expo,ivec2(0),0).r*ev*1.55; x*=1.0-vig*dot(c,c); x=aces(x); float l=dot(x,vec3(0.2126,0.7152,0.0722)); x=max(mix(vec3(l),x,sat),0.0); x=pow(x,vec3(1.0/2.2));
 x+=(h21(gl_FragCoord.xy+fract(time)*61.0)-0.5)/200.0; o=vec4(x,1); })";

// ---------------------------------------------------------------- procedural textures
// Every layer tiles. rgb = colour with a mean near 0.5 (the material tint sets the final
// colour), height gives the normal map, and the last value is a roughness factor.
static const char* TEX_FS = R"(
in vec2 uv; layout(location=0) out vec4 A; layout(location=1) out vec4 Nn; uniform int kind; uniform float texel;
float ph(vec2 i,vec2 per,float s){ i=mod(i,per); return h21(i+s*17.31); }
float pn(vec2 x,vec2 per,float s){ vec2 i=floor(x),f=fract(x); f=f*f*(3.0-2.0*f); return mix(mix(ph(i,per,s),ph(i+vec2(1,0),per,s),f.x),mix(ph(i+vec2(0,1),per,s),ph(i+vec2(1,1),per,s),f.x),f.y); }
float pf(vec2 u,vec2 per,int o,float s){ float a=0.5,r=0.0; for(int i=0;i<o;i++){ r+=a*pn(u*per,per,s+float(i)); per*=2.0; a*=0.5; } return r; }
float grain(vec2 u,float s){ float w=pf(u,vec2(2,3),4,s)*0.10; float a=pf(vec2(u.x,u.y+w),vec2(3,46),4,s+3.0); float k=sin((u.y+w*1.6)*6.2832*9.0+pf(u,vec2(2,5),3,s+7.0)*9.0)*0.5+0.5; return a*0.65+k*0.35; }
float pores(vec2 u,float s){ return smoothstep(0.62,0.80,pn(u*vec2(22,420),vec2(22,420),s)); }
// returns colour in rgb and height in a; rough is written separately
float rr;
vec4 mat(vec2 u){
  vec3 c=vec3(0.5); float h=0.5; rr=0.5;
  if(kind==0){ float n=pf(u,vec2(64),3,1.0); c=vec3(0.47+0.06*n); h=n*0.10; rr=0.47+0.08*n; }                                   // smooth plastic
  else if(kind==1){ float g=grain(u,1.0),p=pores(u,9.0); c=mix(vec3(0.555,0.515,0.475),vec3(0.435,0.385,0.335),smoothstep(0.2,0.8,g)); c*=1.0-0.16*p; h=0.5-0.25*p+0.10*g; rr=0.46+0.14*g; }        // wood grain along u
  else if(kind==2||kind==3){                                                                                                     // strip floor / herringbone
    vec2 id; vec2 q; float len,wid;
    if(kind==2){ float r=floor(u.y*8.0); float o=ph(vec2(r,3),vec2(8,99),2.0); float x=fract(u.x+o)*2.0; id=vec2(floor(x),r); q=vec2(fract(x)*0.5,fract(u.y*8.0)/8.0); len=0.5; wid=0.125; }
    else { vec2 g=u*16.0; float n=4.0; vec2 f=floor(g); float k=mod(f.x-f.y,2.0*n); if(k<n){ id=vec2(f.x-k,f.y); q=vec2(g.x-id.x,g.y-f.y)/16.0; } else { float m=2.0*n-1.0-k; id=vec2(f.x,f.y-m)+0.37; q=vec2(g.y-(f.y-m),g.x-f.x)/16.0; } id=mod(id,16.0); len=n/16.0; wid=1.0/16.0; }
    float rnd=h21(id+5.3); vec2 gu=vec2(q.x*0.7+rnd*7.13,q.y*1.3+rnd*3.7); float g=fract(gu.x)*0.0+pf(vec2(gu.x,gu.y+0.02*pn(gu*6.0,vec2(99),1.0)),vec2(5,90),4,4.0)*0.7+(sin(gu.y*150.0+pn(gu*vec2(7,10),vec2(99),2.0)*8.0)*0.5+0.5)*0.28;
    c=mix(vec3(0.555,0.51,0.465),vec3(0.42,0.365,0.31),smoothstep(0.2,0.85,g))*(0.82+0.36*rnd); vec2 e=min(q,vec2(len,wid)-q); float gap=smoothstep(0.0009,0.0024,min(e.x,e.y)); c*=mix(0.30,1.0,gap); h=0.15*g+gap; rr=mix(0.8,0.40+0.16*g+0.06*rnd,gap); }
  else if(kind==4){ float n=pf(u,vec2(10),5,2.0),f=pf(u,vec2(90),3,5.0); c=vec3(0.485+0.03*n); h=f*0.55+n*0.4; rr=0.50; }                                                              // painted plaster
  else if(kind==5){ vec2 q=fract(u)-0.5; float e=0.5-max(abs(q.x),abs(q.y)); float seam=smoothstep(0.006,0.011,e); vec2 d=fract(u*26.0)-0.5; float s=smoothstep(0.16,0.22,length(d))*1.0; float w=pn(u*48.0,vec2(48),3.0); float pit=smoothstep(0.70,0.80,w); c=vec3(0.50)*mix(0.55,1.0,seam)*(1.0-0.22*(1.0-s))*(1.0-0.12*pit); h=seam-0.5*(1.0-s)-0.3*pit; rr=0.5; }   // acoustic tile
  else if(kind==6){ float n=pn(u*220.0,vec2(220),1.0),m=pn(u*110.0,vec2(110),4.0),b=pf(u,vec2(6),3,2.0); c=vec3(0.36+0.22*n+0.08*m)*(0.92+0.16*b); h=n*0.8+m*0.5; rr=0.5; }                     // carpet
  else if(kind==7){ vec2 q=u*120.0; float a=sin(q.x*3.14159)*sin(q.y*3.14159); float n=pn(u*300.0,vec2(300),2.0); c=vec3(0.44+0.10*abs(a)+0.06*n); h=abs(a)*0.8; rr=0.5; }                          // woven cloth
  else if(kind==8){ float n=pf(u,vec2(5,3),5,3.0),s=pf(vec2(u.x*1.0+u.y*0.0,u.y),vec2(4,40),4,6.0),f=pf(u,vec2(200),2,8.0); c=vec3(0.44)+0.13*vec3(n)+0.07*vec3(s)-0.02; h=f*0.4; rr=0.50+0.06*n; }          // chalkboard with wiped dust
  else if(kind==9){ vec2 q=u*vec2(4,12); float r=floor(q.y); q.x+=0.5*mod(r,2.0); vec2 id=vec2(mod(floor(q.x),4.0),r); vec2 f=fract(q); vec2 e=min(f,1.0-f)*vec2(0.25,0.0833); float w=0.004*pn(u*40.0,vec2(40),1.0); float m=smoothstep(0.0035,0.0075,min(e.x,e.y)-w); float rn=h21(id+2.0),n=pf(u,vec2(50),4,2.0); c=mix(vec3(0.62,0.60,0.56),vec3(0.56,0.46,0.42)*(0.72+0.5*rn)*(0.75+0.5*n),m); h=m*(0.8+0.5*n); rr=0.5; }                                 // brick
  else if(kind==10){ float n=pf(u,vec2(1,400),3,1.0),m=pf(u,vec2(2,60),2,2.0); c=vec3(0.46+0.08*n); h=n*0.35; rr=0.42+0.18*m; }                                                                          // brushed metal
  else if(kind==11){ float n=pn(u*60.0,vec2(60),1.0),m=pn(u*130.0,vec2(130),2.0); float d=smoothstep(0.68,0.78,n); c=mix(vec3(0.60,0.49,0.36),vec3(0.36,0.25,0.15),d)*(0.8+0.4*m); h=m*0.7-d*0.4; rr=0.5; }           // cork
  else if(kind==12){ vec2 q=fract(u*2.0); vec2 id=mod(floor(u*2.0),2.0); float e=min(min(q.x,1.0-q.x),min(q.y,1.0-q.y)); float s=smoothstep(0.003,0.008,e); float n=pf(u,vec2(9),5,1.0),f=pn(u*180.0,vec2(180),3.0); float fl=smoothstep(0.80,0.90,f); c=vec3(0.48+0.05*n)*(0.96+0.08*h21(id+3.0)); c=mix(c,c*0.72,fl*0.6); c*=mix(0.62,1.0,s); h=s+0.04*n; rr=mix(0.8,0.42+0.16*n,s); }        // vinyl tile with flecks
  else if(kind==13){ float n=pn(vec2(u.x*2.0,u.y*260.0),vec2(2,260),1.0); c=vec3(0.40+0.18*n); h=n; rr=0.5; }                                                                                              // page edges
  else if(kind==14){ float n=pf(u,vec2(5),5,1.0),b=pn(u*170.0,vec2(170),6.0); c=mix(vec3(0.34,0.50,0.16),vec3(0.46,0.62,0.22),n)*(0.6+0.7*b); h=b; rr=0.5; }                                                    // grass
  else if(kind==15){ float n=pf(u,vec2(34),4,1.0),m=pf(u,vec2(80),3,4.0); float v=abs(n-0.47)*9.0; c=vec3(0.44+0.10*m+0.03*min(v,1.0)); h=min(v,1.0)*0.6+m*0.3; rr=0.46+0.1*m; }                                       // leather
  else if(kind==16){ float y=abs(fract(u.y*1.0)-0.5); float v=abs(fract(u.x*9.0-y*3.0)-0.5); float k=smoothstep(0.06,0.0,v)+smoothstep(0.03,0.0,y); c=vec3(0.46+0.10*k)*(0.9+0.2*pn(u*30.0,vec2(30),2.0)); h=-k*0.6; rr=0.45; }      // leaf
  else if(kind==17){ float n=pf(u,vec2(7),6,1.0); c=vec3(0.42+0.16*n); h=n*0.6+0.3*pn(u*90.0,vec2(90),2.0); rr=0.48; }                                                                                      // concrete
  else if(kind==18){ float v=0.0; vec2 p=u*26.0,i=floor(p),f=fract(p); float d1=9.0; float rnd=0.0; for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++){ vec2 g=vec2(x,y); vec2 id=mod(i+g,26.0); vec2 o=vec2(h21(id+1.1),h21(id+7.7)); float d=length(g+o-f)/(0.35+0.6*h21(id+3.3)); if(d<d1){ d1=d; rnd=h21(id+5.5); } } float chip=smoothstep(0.62,0.52,d1); vec3 cc=rnd<0.4?vec3(0.30,0.29,0.28):rnd<0.7?vec3(0.62,0.50,0.40):vec3(0.66); c=mix(vec3(0.52,0.51,0.49),cc,chip); h=0.0; rr=0.40+0.06*rnd; }  // terrazzo
  return vec4(c,h);
}
void main(){ vec4 a=mat(uv); float r=rr; float hx=mat(uv+vec2(texel,0)).a-a.a, hy=mat(uv+vec2(0,texel)).a-a.a; vec2 n=clamp(-vec2(hx,hy)*1.6,-1.0,1.0); A=vec4(pow(clamp(a.rgb,0.0,1.0),vec3(1.0/2.2)),1); Nn=vec4(n*0.5+0.5,r,1.0); })";
