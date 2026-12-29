// translated from Babylon (vertex:gnearCardA0 / fragment:gnearCardA0) by godot-spike/tools/bjs2godot.mjs
shader_type spatial;
#ifdef BJS_GROUND
#ifdef BJS_GROUND_DEPTH
render_mode unshaded, cull_disabled, depth_draw_always;
#else
render_mode unshaded, cull_disabled, depth_draw_never;
#endif
#else
render_mode unshaded, cull_disabled;
#endif
#define NUM_BONE_INFLUENCERS 0
#define NUM_MORPH_INFLUENCERS 0
global uniform vec3 bjs_eye;
global uniform float bjs_time;
uniform float groundLayer = 3.0;   // a material value (an instance uniform per mesh overflowed the Godot buffer over a large area)
uniform float layerPush = 0.08;
#define uTime (bjs_time + 100.700)
uniform vec3 uSky;
uniform vec3 uSunCol;
uniform vec3 uSunDir;
uniform vec3 uFog;
uniform float uFogD;
uniform float uExpo;
uniform vec3 uCam;
uniform vec3 uMaskO;
uniform sampler2D uMask : filter_nearest, repeat_disable;
uniform float uBaseY;
uniform sampler2D uHeight : filter_nearest, repeat_disable;
uniform vec4 uLayer;
uniform vec4 uCH;
uniform vec4 uCW;
uniform vec4 uCWind;
uniform vec4 uCStraw;
uniform vec4 uK0;
uniform vec4 uK1;
uniform vec4 uK2;
uniform vec2 uInOut;
uniform sampler2D uTex : filter_linear_mipmap_anisotropic, repeat_enable;
varying vec3 vBase;
varying vec2 vUv;
varying vec3 vW;
vec3 bjs_lin(vec3 c) { c = clamp(c, 0.0, 1.0); return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
vec2 bjs_v2(float a) { return vec2(a); }
vec2 bjs_v2(vec2 a) { return a; }
vec2 bjs_v2(vec3 a) { return a.xy; }
vec2 bjs_v2(vec4 a) { return a.xy; }
vec2 bjs_v2(ivec2 a) { return vec2(a); }
vec2 bjs_v2(uvec2 a) { return vec2(a); }
vec3 bjs_v3(float a) { return vec3(a); }
vec3 bjs_v3(vec3 a) { return a; }
vec3 bjs_v3(vec4 a) { return a.xyz; }
vec3 bjs_v3(ivec3 a) { return vec3(a); }
vec4 bjs_v4(float a) { return vec4(a); }
vec4 bjs_v4(vec4 a) { return a; }
vec4 bjs_v4(ivec4 a) { return vec4(a); }
vec4 bjs_push(vec4 c, float layer, float push, mat4 P, mat4 IP) { if (layer >= 2.5) return c; float s = 1.0 + (2.0 - min(layer, 2.0)) * push; vec4 v = IP * c; return P * vec4(v.xyz / v.w * s, 1.0); }
float hash12(vec2 p){vec3 p3=fract(bjs_v3(p.xyx)*.1031);
p3+=dot(p3,p3.yzx+33.33);
return fract((p3.x+p3.y)*p3.z);
}
float hash13(vec3 p3){p3=fract(p3*.1031);
p3+=dot(p3,p3.zyx+31.32);
return fract((p3.x+p3.y)*p3.z);
}
vec2 hash22(vec2 p){vec3 p3=fract(bjs_v3(p.xyx)*vec3(.1031,.1030,.0973));
p3+=dot(p3,p3.yzx+33.33);
return fract((p3.xx+p3.yz)*p3.zy);
}
float vnoise(vec2 p){vec2 i=floor(p),f=fract(p);
f=f*f*(3.0-2.0*f);
return mix(mix(hash12(i),hash12(i+vec2(1,0)),f.x),mix(hash12(i+vec2(0,1)),hash12(i+vec2(1,1)),f.x),f.y);
}
float maskType(vec2 p){
vec2 uv=(p-uMaskO.xy)/uMaskO.z;
if(uv.x<0.0||uv.y<0.0||uv.x>=1.0||uv.y>=1.0)return 0.0;
return floor(texture(uMask,uv).r*255.0/50.0+0.5);
}
float pick(vec4 v,float t){return t<1.5?v.x:t<2.5?v.y:t<3.5?v.z:v.w;
}
float groundY(vec2 p) {
float n = 65.0;
vec2 g = clamp((p - uMaskO.xy) / uMaskO.z, 0.0, 1.0) * (n - 1.0);
vec2 i = min(floor(g), bjs_v2(n - 2.0));
vec2 f = g - i;
vec2 t = (i + 0.5) / n;
float d = 1.0 / n;
float a = texture(uHeight, t).r, b = texture(uHeight, t + vec2(d, 0.0)).r;
float c = texture(uHeight, t + vec2(0.0, d)).r, e = texture(uHeight, t + vec2(d, d)).r;
return mix(mix(a, b, f.x), mix(c, e, f.x), f.y);
}
float groundLift(vec2 p) {
float gx = groundY(p + vec2(1.0, 0.0)) - groundY(p - vec2(1.0, 0.0));
float gz = groundY(p + vec2(0.0, 1.0)) - groundY(p - vec2(0.0, 1.0));
return min(0.80, 0.80 * 0.5 * length(vec2(gx, gz)));
}
float gHash(vec2 p) {
p = mod(p, 997.0);
vec3 q = fract(bjs_v3(p.xyx) * 0.1031);
q += dot(q, q.yzx + 33.33);
return fract((q.x + q.y) * q.z);
}
float gNoise(vec2 p) {
vec2 i = floor(p);
vec2 f = fract(p);
f = f * f * (3.0 - 2.0 * f);
return mix(mix(gHash(i), gHash(i + vec2(1.0, 0.0)), f.x), mix(gHash(i + vec2(0.0, 1.0)), gHash(i + vec2(1.0, 1.0)), f.x), f.y);
}
float gPick(vec4 v, float t) { return t < 1.5 ? v.x : t < 2.5 ? v.y : t < 3.5 ? v.z : v.w;
}
vec4 grassField(vec2 p, float t) {
float amt = gPick(vec4(0.0000, 0.0000, 0.3200, 0.5000), t);
float m1 = gNoise(p / 57.0000);
float m2 = gNoise(p / 19.0000 + 7.3);
float mm = m1 * 0.6 + m2 * 0.4;
float dry = smoothstep(0.80 - amt * 0.8, 1.0 - amt * 0.8, mm) * step(0.001, amt);
vec3 greenC = t > 3.5 ? vec3(0.4350, 0.4640, 0.1885) : vec3(0.3740, 0.4420, 0.2040);
vec3 dryC = t > 3.5 ? vec3(0.4935, 0.4305, 0.2625) : vec3(0.4600, 0.3910, 0.2185);
greenC = mix(greenC, vec3(0.4480, 0.4640, 0.2720), smoothstep(0.45, 0.8, m2) * gPick(vec4(0.0000, 0.2200, 0.7000, 0.7000), t));
vec3 c = mix(greenC, dryC, dry);
float m3 = gNoise(p / 5.5000 + 13.1);
float calm = gPick(vec4(0.1200, 0.2800, 1.0000, 1.0000), t);
float lum = (1.0 + (m1 - 0.5) * 0.4000 * gPick(vec4(0.2500, 0.5500, 1.0000, 1.0000), t)) * (1.0 + (m2 - 0.5) * 0.3400 * calm) * (1.0 + (m3 - 0.5) * 0.4200 * calm);
float wearOdds = gPick(vec4(0.0000, 0.0400, 1.0000, 0.2000), t);
float wear = smoothstep(0.72, 0.9, gNoise(p / 7.0000 + 21.7) * 0.7 + m3 * 0.3) * wearOdds;
float tall = t < 2.5 ? 0.85 + 0.15 * m3 : t < 3.5 ? mix(0.45, 1.0, m2) : 0.3 + 0.7 * smoothstep(0.2, 0.7, m3);
return vec4(c * lum, tall * (1.0 - 0.9 * wear));
}
vec3 lightUp(vec3 n){
float ndl=dot(n,uSunDir);
  
return uSky*(0.5+0.5*n.y)+uSunCol*max(ndl,0.0);
}
vec3 applyFog(vec3 c,float d){float f=1.0-exp(-d*uFogD);
return mix(c,uFog,clamp(f,0.0,1.0));
}
vec2 windAt(vec2 p,float t){
float g=sin(dot(p,vec2(0.55,0.35))-t*1.4)*0.5+0.5;
float n=vnoise(p*0.09+vec2(t*0.25,0.0));
return vec2(0.8,0.6)*(0.25+0.75*g)*(0.5+0.8*n);
}
void vertex() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  mat4 bjs_M = bjs_S * MODEL_MATRIX * bjs_S;
  mat4 world = mat4(1.0);
  vec4 world0 = bjs_M[0]; vec4 world1 = bjs_M[1]; vec4 world2 = bjs_M[2]; vec4 world3 = bjs_M[3];
  mat4 view = bjs_S * VIEW_MATRIX * bjs_S; mat4 projection = PROJECTION_MATRIX * bjs_S;
  mat4 viewProjection = PROJECTION_MATRIX * VIEW_MATRIX * bjs_S;
  mat4 bjs_R = VIEW_MATRIX; bjs_R[3] = vec4(0.0, 0.0, 0.0, 1.0); mat4 vpRel = PROJECTION_MATRIX * bjs_R * bjs_S;
  mat4 worldViewProjection = viewProjection * world; mat4 worldView = view * world;
  vec3 position = vec3(VERTEX.x, VERTEX.y, -VERTEX.z);
  vec2 uv = UV;
  vec4 bjs_pos = vec4(0.0);
do {

float N=floor(2.0*uLayer.x/uLayer.y+0.5);
vec2 base=floor(uCam.xz/uLayer.y)-N*0.5;
vec2 cell=base+mod(world0.xy-base,N);
vec3 s3=vec3(cell,world0.z);
vec2 rj=hash22(cell*1.37+world0.z*vec2(7.7,3.1));
vec4 r=vec4(hash13(s3+11.0),hash13(s3+23.0),hash13(s3+37.0),hash13(s3+51.0));
vec2 pos=(cell+rj)*uLayer.y;
float d=length(pos-uCam.xz);
float t0=maskType(pos);
float keep=0.0;
if(t0>2.5){
float a=smoothstep(pick(uK1,t0),pick(uK2,t0),d);
keep=pick(uK0,t0)*(1.0-a);
keep*=uLayer.z>0.5?smoothstep(uInOut.x,uInOut.y,d):1.0;
}
float h=pick(uCH,t0)*mix(0.35,1.0,pow(r.w,1.5));
vec4 fld=grassField(pos,t0);
h*=fld.a*1.1;
if(r.x>keep||h<0.01){bjs_pos=vec4(0.0,0.0,2.0,1.0);
vBase=bjs_v3(0.0);
vUv=bjs_v2(0.0);
vW=bjs_v3(0.0);
break;
}
float t=position.y;
float a=r.y*3.14159+position.z*1.0472;
vec2 dir=vec2(cos(a),sin(a));
float sz=pick(uCW,t0);
vec2 wnd=windAt(pos,uTime)*pick(uCWind,t0)*h;
vec2 off=wnd*t*t+vec2(cos(r.z*6.28),sin(r.z*6.28))*0.55*h*0.3*t*t;
vec3 wp=vec3(pos.x+dir.x*position.x*sz+off.x,groundY(pos)+h*t,pos.y+dir.y*position.x*sz+off.y);
vec3 col=fld.rgb*(0.85+0.3*r.x/max(keep,0.001));
col=mix(col,vec3(0.78,0.68,0.38),0.6*step(r.z,pick(uCStraw,t0)));
vBase=col;
vUv=uv;
vW=wp;
bjs_pos=viewProjection*vec4(wp,1.0);

} while (false);
  POSITION = bjs_push(bjs_pos, groundLayer, layerPush, PROJECTION_MATRIX, INV_PROJECTION_MATRIX);
}
void fragment() {
  mat4 bjs_S = mat4(vec4(1.0,0.0,0.0,0.0), vec4(0.0,1.0,0.0,0.0), vec4(0.0,0.0,-1.0,0.0), vec4(0.0,0.0,0.0,1.0));
  vec4 bjs_out = vec4(0.0);

vec4 tx=texture(uTex,vUv,-0.5);
if(tx.a<0.45)discard;
float ao=mix(0.5,1.25,vUv.y)*(0.75+0.5*tx.r);
vec3 c=vBase*ao*lightUp(vec3(0.0,1.0,0.0))*uExpo;
bjs_out=vec4(applyFog(c,length(uCam-vW)),1.0);

  ALBEDO = bjs_lin(bjs_out.rgb);
#ifdef BJS_GROUND
  ALPHA = 1.0;
#endif

}