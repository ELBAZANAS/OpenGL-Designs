// Planet data and the GLSL that paints every body. No image files are used: all
// surfaces come from layered noise evaluated on the sphere.
#pragma once

struct Body {
    const char* name; int kind; float radius, orbit, period, day, tilt, incl; uint32_t tint;   // radius and orbit in scene units, period in Earth days, day in hours
    const char* facts[4];
};
// Sizes and distances are compressed so that all planets fit on one screen; periods,
// day lengths, axial tilts and inclinations are the real values.
static const Body BODIES[] = {
    { "Sun",     0, 3.00f,  0,    0,       609.1f,  7.25f,  0,    0xffb347, { "Diameter 1,392,700 km", "Surface about 5,500 \xC2\xB0""C", "99.8% of the system's mass", "Turns once in about 25 days" } },
    { "Mercury", 1, 0.34f,  5.0f, 87.97f,  1407.6f, 0.03f,  7.0f, 0xb8a99a, { "Diameter 4,879 km", "57.9 million km from the Sun", "Year: 88 days", "Moons: 0" } },
    { "Venus",   2, 0.58f,  6.9f, 224.7f, -5832.5f, 2.64f,  3.39f,0xe8c27a, { "Diameter 12,104 km", "108.2 million km from the Sun", "Year: 225 days, spins backwards", "Moons: 0" } },
    { "Earth",   3, 0.62f,  9.2f, 365.26f, 23.93f,  23.44f, 0,    0x6fb7ff, { "Diameter 12,742 km", "149.6 million km from the Sun", "Year: 365.26 days", "Moons: 1" } },
    { "Mars",    4, 0.45f, 11.7f, 686.98f, 24.62f,  25.19f, 1.85f,0xe0794a, { "Diameter 6,779 km", "227.9 million km from the Sun", "Year: 687 days", "Moons: 2" } },
    { "Jupiter", 5, 1.55f, 17.0f, 4332.6f, 9.93f,   3.13f,  1.31f,0xe0b98c, { "Diameter 139,820 km", "778.5 million km from the Sun", "Year: 11.9 Earth years", "The largest planet" } },
    { "Saturn",  6, 1.28f, 22.8f, 10759.f, 10.66f,  26.73f, 2.49f,0xe9d4a0, { "Diameter 116,460 km", "1.43 billion km from the Sun", "Year: 29.5 Earth years", "Rings of ice and rock" } },
    { "Uranus",  7, 0.92f, 28.0f, 30688.f, -17.24f, 82.23f, 0.77f,0x9fe3e6, { "Diameter 50,724 km", "2.87 billion km from the Sun", "Year: 84 Earth years", "Spins on its side" } },
    { "Neptune", 8, 0.88f, 32.6f, 60182.f, 16.11f,  28.32f, 1.77f,0x4f7dff, { "Diameter 49,244 km", "4.50 billion km from the Sun", "Year: 165 Earth years", "Fastest winds of all planets" } },
};
static const int NB = 9;

static const char* NOISE = R"(
float hash(vec3 p){ p=fract(p*0.3183099+vec3(0.71,0.113,0.419)); p*=17.0; return fract(p.x*p.y*p.z*(p.x+p.y+p.z)); }
float noise(vec3 x){ vec3 i=floor(x),f=fract(x); f=f*f*f*(f*(f*6.0-15.0)+10.0);
 return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),f.x),mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),f.x),f.y),mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),f.x),mix(hash(i+vec3(0,1,1)),hash(i+vec3(1,1,1)),f.x),f.y),f.z); }
const mat3 R3=mat3(0.0,0.8,0.6,-0.8,0.36,-0.48,-0.6,-0.48,0.64);
float fbm(vec3 p,int o){ float a=0.5,s=0.0; for(int i=0;i<o;i++){ s+=a*noise(p); p=R3*p*2.02; a*=0.5; } return s; }
// Craters: the nearest random point in a cell grid makes a bowl with a raised rim.
float crater(vec3 p){ vec3 i=floor(p),f=fract(p); float h=0.0; for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int z=-1;z<=1;z++){ vec3 g=vec3(x,y,z); float r=hash(i+g); vec3 o=vec3(hash(i+g+7.1),hash(i+g+3.7),hash(i+g+9.2)); float d=length(g+o-f)/(0.18+0.34*r); h+=r>0.45?(smoothstep(1.25,1.0,d)*smoothstep(0.75,1.0,d)*0.6-smoothstep(1.0,0.2,d)*0.8):0.0; } return h; }
)";

static const char* PLANET_FS = R"(
in vec3 wp,wn,op; out vec4 o;
uniform vec3 eye,tint,sunPos; uniform int kind; uniform float time,ringIn,ringOut,bright; uniform vec3 ringN,center; uniform vec4 moon;
float relief(vec3 p){
  if(kind==1||kind==9) return crater(p*3.0)*0.5+crater(p*7.0+3.0)*0.35+crater(p*15.0)*0.2+fbm(p*6.0,5)*0.6;
  if(kind==4) return fbm(p*3.0,6)*1.1+crater(p*13.0)*0.06;
  if(kind==3) return max(fbm(p*1.7+4.2,7)-0.515,0.0)*4.0;
  return 0.0;
}
vec3 bands(vec3 p,vec3 a,vec3 b,vec3 c,float f,float turb){
  float lat=p.y+turb*(fbm(vec3(p.x*2.5,p.y*9.0,p.z*2.5)+vec3(time*0.02,0,0),5)-0.5);
  float k=fbm(vec3(1.7,lat*f,4.1),4)*1.5-0.22; float fine=fbm(vec3(p.x*5.0,lat*f*3.2,p.z*5.0),4);
  vec3 m=mix(a,b,smoothstep(0.30,0.58,k)); m=mix(m,c,smoothstep(0.58,0.80,k)); return m*(0.80+0.42*fine);
}
void main(){
  vec3 p=normalize(op), N=normalize(wn), V=normalize(eye-wp), L=normalize(sunPos-wp); vec3 c=tint; float spec=0.0, night=0.0, cloud=0.0; vec3 atm=vec3(0); float atmK=0.0;
  if(kind==1){ c=mix(vec3(0.20,0.18,0.165),vec3(0.52,0.47,0.43),fbm(p*4.0,6)); c*=0.8+0.5*fbm(p*18.0,4); c+=0.16*smoothstep(0.1,0.4,crater(p*7.0+3.0)); }
  else if(kind==9){ c=mix(vec3(0.16),vec3(0.50,0.49,0.47),smoothstep(0.36,0.60,fbm(p*2.1+1.0,6))); c*=0.85+0.35*fbm(p*14.0,4); }
  else if(kind==2){ vec3 q=p*2.0+vec3(0,0,time*0.01); float w=fbm(q+1.8*vec3(fbm(q*1.6,4),fbm(q*1.6+5.0,4)*0.3,fbm(q*1.6+9.0,4)),6); c=mix(vec3(0.62,0.38,0.16),vec3(0.95,0.82,0.55),smoothstep(0.28,0.66,w)); atm=vec3(1.0,0.85,0.5); atmK=0.5; }
  else if(kind==3){
    float h=fbm(p*1.7+4.2,7), land=smoothstep(0.510,0.522,h), lat=abs(p.y);
    vec3 sea=mix(vec3(0.004,0.022,0.09),vec3(0.02,0.16,0.26),smoothstep(0.40,0.515,h));
    float dry=fbm(p*3.3+11.0,5); vec3 g=mix(vec3(0.035,0.12,0.025),vec3(0.42,0.31,0.14),smoothstep(0.42,0.60,dry+0.18*(1.0-smoothstep(0.1,0.5,lat)))); g=mix(g,vec3(0.28,0.24,0.20),smoothstep(0.62,0.72,h));
    c=mix(sea,g,land); float ice=smoothstep(0.80,0.88,lat+0.16*(fbm(p*5.0,5)-0.5)); c=mix(c,vec3(0.88,0.93,0.97),ice);
    float a=time*0.012; vec3 q=vec3(p.x*cos(a)+p.z*sin(a),p.y*1.5,-p.x*sin(a)+p.z*cos(a)); float w=fbm(q*2.4+1.3*fbm(q*2.0+3.0,4),7); cloud=smoothstep(0.53,0.80,w);
    spec=(1.0-land)*(1.0-ice)*(1.0-cloud); night=land*(1.0-ice)*(1.0-0.7*cloud)*smoothstep(0.54,0.70,fbm(p*22.0,4))*smoothstep(0.45,0.60,fbm(p*5.0+2.0,3)); atm=vec3(0.30,0.58,1.0); atmK=0.9;
  }
  else if(kind==4){ float h=fbm(p*2.3+7.0,7); c=mix(vec3(0.30,0.10,0.045),vec3(0.78,0.38,0.18),smoothstep(0.34,0.62,h)); c=mix(c,vec3(0.16,0.075,0.05),0.6*smoothstep(0.55,0.68,fbm(p*1.6+2.0,5))); c=mix(c,vec3(0.93,0.93,0.95),smoothstep(0.90,0.94,abs(p.y)+0.08*(fbm(p*7.0,4)-0.5))); atm=vec3(1.0,0.6,0.4); atmK=0.28; }
  else if(kind==5){ c=bands(p,vec3(0.42,0.21,0.11),vec3(0.80,0.56,0.36),vec3(0.95,0.86,0.72),7.0,0.16);
    vec2 s=vec2(atan(p.z,p.x)-0.9,p.y+0.36)*vec2(1.0,2.1); float d=length(s); float sw=fbm(vec3(s*9.0/(0.4+d),d*14.0),4); c=mix(c,mix(vec3(0.70,0.22,0.11),vec3(0.90,0.50,0.32),sw),smoothstep(0.30,0.22,d)); c=mix(c,vec3(0.95,0.87,0.76),0.6*smoothstep(0.06,0.0,abs(d-0.32))); atm=vec3(1.0,0.85,0.65); atmK=0.22; }
  else if(kind==6){ c=bands(p,vec3(0.60,0.43,0.22),vec3(0.86,0.69,0.42),vec3(0.95,0.85,0.62),5.0,0.05); atm=vec3(1.0,0.9,0.65); atmK=0.22; }
  else if(kind==7){ c=mix(vec3(0.30,0.66,0.74),vec3(0.52,0.85,0.88),smoothstep(-0.6,0.9,p.y))*(0.95+0.08*fbm(vec3(1,p.y*8.0,2),3)); atm=vec3(0.6,0.95,1.0); atmK=0.45; }
  else if(kind==8){ c=bands(p,vec3(0.05,0.13,0.52),vec3(0.10,0.27,0.80),vec3(0.22,0.45,0.95),3.5,0.12); float w=fbm(vec3(p.x*3.0,p.y*16.0,p.z*3.0)+time*0.02,5); c=mix(c,vec3(0.85,0.92,1.0),0.5*smoothstep(0.66,0.80,w)); vec2 s=vec2(atan(p.z,p.x)+0.4,p.y+0.3)*vec2(1.0,2.0); c*=1.0-0.45*smoothstep(0.26,0.12,length(s)); atm=vec3(0.3,0.5,1.0); atmK=0.55; }
  // Bump mapping from the height function.
  if(kind==1||kind==9||kind==4||kind==3){ float e=0.004, h0=relief(p); vec3 t=normalize(abs(p.y)<0.9?cross(p,vec3(0,1,0)):cross(p,vec3(1,0,0))), b=cross(p,t);
    float k=kind==3?0.02*(1.0-cloud):0.028; vec3 g=((relief(normalize(p+e*t))-h0)*t+(relief(normalize(p+e*b))-h0)*b)/e*k; mat3 M=mat3(0); N=normalize(N-(g-N*dot(g,N))*1.0); }
  float d=dot(N,L), lit=smoothstep(-0.03,0.25,d)*max(d,0.0)+0.02*smoothstep(-0.2,0.1,d);
  if(kind==3||kind==2) lit=smoothstep(-0.12,0.35,d)*max(d*0.9+0.1,0.0);
  // Shadow of the rings on the planet.
  if(ringOut>0.0){ float q=dot(L,ringN), t=dot(center-wp,ringN)/q; if(t>0.0){ float r=length(wp+L*t-center); float a=smoothstep(ringIn,ringIn*1.02,r)*smoothstep(ringOut,ringOut*0.98,r); lit*=1.0-0.75*a*(0.55+0.45*noise(vec3(r*26.0,0,0))); } }
  // Eclipse by the moon (moon.w = radius).
  if(moon.w>0.0){ vec3 m=moon.xyz-wp; float t=dot(m,L), q=length(m-L*t); if(t>0.0) lit*=smoothstep(moon.w*0.55,moon.w*1.25,q); }
  c=pow(c,vec3(1.25)); vec3 r=c*(lit*1.25+mix(0.006,0.55,bright));
  if(kind==3){ r=mix(r,vec3(0.80)*(lit*1.15+mix(0.006,0.5,bright)),cloud*0.92); vec3 H=normalize(L+V); r+=spec*vec3(1.0,0.9,0.75)*pow(max(dot(N,H),0.0),90.0)*1.6*smoothstep(0.0,0.2,d); r+=night*vec3(1.0,0.66,0.28)*1.3*smoothstep(0.08,-0.15,d)*(1.0-bright); }
  float f=pow(1.0-max(dot(normalize(wn),V),0.0),3.0); r+=atm*atmK*f*(smoothstep(-0.25,0.5,d)*1.5);
  o=vec4(r,1);
})";
