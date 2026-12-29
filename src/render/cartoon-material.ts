/**
 * The material everything ALIVE is drawn with: cars, buses, trains, people, birds, planes, street furniture.
 *
 * It is deliberately a different look from the buildings. The facades are painted with real materials and
 * real shading because a street has to be believable; the things moving through it are flat-shaded, saturated
 * and simple, because a city that is busy enough to feel alive cannot afford a detailed model per car, and
 * because a slightly cartoon car reads instantly at forty metres where a realistic one at the same triangle
 * budget reads as a grey smudge.
 *
 * Everything is drawn with **thin instances**: one mesh per kind, one matrix and one colour per copy, one
 * draw call for all of them. Two hundred people and forty cars cost two draw calls, which is what makes the
 * streets affordable at all.
 *
 * Shading is three terms and no texture: a flat sun, a sky/ground hemisphere, and a rim light that lifts the
 * silhouette off the background. The rim is the one that does the cartoon work — without it a dark car in
 * shadow against a dark road disappears.
 */
import { Vector3 } from '@babylonjs/core/Maths/math.vector'
import { bindCameraRelative } from './camera-relative.ts'
import { Constants } from '@babylonjs/core/Engines/constants'
import { Effect } from '@babylonjs/core/Materials/effect'
import { Texture } from '@babylonjs/core/Materials/Textures/texture'
import { ShaderMaterial } from '@babylonjs/core/Materials/shaderMaterial'
import type { Scene } from '@babylonjs/core/scene'
import { DAYLIGHT, FACADE_DETAIL, NIGHT, type SkyLook } from './facade-material.ts'

/**
 * Two vertex shaders, because a mesh either IS thin-instanced or is not, and the difference is not optional.
 *
 * The instanced one reads the per-copy matrix from `world0..world3`, which Babylon supplies only for thin
 * instances. Used on an ordinary mesh those attributes are undefined, every vertex is multiplied by garbage,
 * and the result is a fan of enormous triangles radiating from the middle of the screen — which is exactly
 * what the street furniture did when it borrowed the instanced material.
 */
const VERTEX = `
precision highp float;
attribute vec3 position;
attribute vec3 normal;
attribute vec4 color;
// thin instancing: Babylon feeds the per-copy matrix in as four vec4 attributes
attribute vec4 world0;
attribute vec4 world1;
attribute vec4 world2;
attribute vec4 world3;
attribute vec4 instColor;
uniform mat4 viewProjection;
uniform mat4 vpRel;
uniform vec3 camPos;
uniform vec3 eye;
varying vec3 vNormal;
varying vec4 vColour;
varying float vDepth;
varying vec3 vView;
varying vec3 vWorld;
varying float vSurface;
varying vec2 vUV;
void main(void) {
  mat4 W = mat4(world0, world1, world2, world3);
  vec4 wp = W * vec4(position, 1.0);
  vWorld = wp.xyz;
  // camera-relative (owner, 2026-12-04: z-fighting on every window at Versailles, 16 km out): see bindCameraRelative
  gl_Position = vpRel * vec4(wp.xyz - camPos, 1.0);
  vNormal = normalize(mat3(W) * normal);
  // instColor.a says how much of the instance colour replaces the mesh's own: 1 for a car's body panels,
  // 0 for its windows and wheels, which must stay dark whatever colour the car is painted
  // color.a of 0.5 marks a light source — see EMIT in models.ts. Only a full 1.0 means "recolour me".
  float body = step(0.9, color.a);
  vColour = vec4(mix(color.rgb, instColor.rgb, instColor.a * body), step(0.4, color.a) * (1.0 - body));
  vView = normalize(wp.xyz - eye);
  vDepth = gl_Position.w;
  vSurface = 0.0;
  vUV = vec2(0.0);
}
`

const FRAGMENT = `
precision highp float;
varying vec3 vNormal;
varying vec4 vColour;
varying float vDepth;
varying vec3 vView;
uniform vec3 sunDir;
uniform vec3 sunColour;
uniform vec3 skyColour;
uniform vec3 groundColour;
uniform vec3 fogColour;
uniform float fogDensity;
uniform float night;
uniform float stone;
uniform float flood;
uniform float marine;
uniform sampler2D rockTex;
varying vec3 vWorld;
varying float vSurface;
varying vec2 vUV;
// a hash that stays uniform at world coordinates in the thousands (sin-based ones do not, on a GPU)
float hash2(vec2 p) {
  vec3 p3 = fract(vec3(p.xyx) * 0.1031);
  p3 += dot(p3, p3.yzx + 33.33);
  return fract((p3.x + p3.y) * p3.z);
}
float vnoise(vec2 p) {
  vec2 i = floor(p);
  vec2 f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(hash2(i), hash2(i + vec2(1.0, 0.0)), f.x), mix(hash2(i + vec2(0.0, 1.0)), hash2(i + vec2(1.0, 1.0)), f.x), f.y);
}
/*
 * STONE AGE (owner, 2026-11-26: Paris fronts "a little bit too perfect"; the Pariscivic kit's stone and render). The
 * ashlar and dressed-stone blocks were all one clean cream. Menu → Settings → Graphics → Detailed facades: FACADE_DETAIL
 * 1 adds bedding, a wider tone per block and the odd replaced block (arithmetic only, phones on Auto); 2 adds the black
 * crust of an uncleaned front and each block's lit top arris and shaded underside. Tunables: A_ below.
 */
#ifndef FACADE_DETAIL
#define FACADE_DETAIL 0
#endif
#define A_BLOCK 0.04       // extra tone per block, ±, on top of the builder's own
#define A_NEW 0.06         // a replaced block: this much paler, and cooler
#define A_NEW_ODDS 0.05    // the share of blocks replaced
#define A_MOTTLE 0.065     // bedding in the stone, ±
#define A_HUE 0.03         // warm/cool drift, ±
#define A_SOOT 0.14        // black crust: this much darker
#define A_SOOT_COVER 0.62  // noise level it starts at (higher = less)
#define A_EDGE 0.09        // a block's top arris lighter, its underside darker, by this
// (p: metres across and up the face; blk: the block's row and column; fy: 0..1 up the block; near: the fine terms' fade)
vec3 aged(vec3 c, vec2 p, vec2 blk, float fy, float near) {
#if FACADE_DETAIL > 0
  c *= 1.0 + (hash2(blk + 7.3) - 0.5) * 2.0 * A_BLOCK * near;
  c = mix(c, c * vec3(0.99, 1.0, 1.04) * (1.0 + A_NEW), step(1.0 - A_NEW_ODDS, hash2(blk * 1.7 + 3.1)) * near);
  float bed = vnoise(p / vec2(2.6, 0.8)) * 0.6 + vnoise(p / vec2(0.9, 0.35)) * 0.4 - 0.5;
  c *= 1.0 + 2.0 * A_MOTTLE * bed;
  c *= 1.0 + vec3(1.0, 0.2, -1.0) * (2.0 * A_HUE * (vnoise(p / 4.3 + 11.0) - 0.5));
#endif
#if FACADE_DETAIL > 1
  float crust = smoothstep(A_SOOT_COVER, A_SOOT_COVER + 0.2, vnoise(p / vec2(3.0, 5.0) + 23.0)) * (0.35 + 0.65 * vnoise(vec2(p.x / 0.7, p.y / 6.0) + 9.0));
  c = mix(c, mix(c, vec3(dot(c, vec3(0.333))), 0.3) * (1.0 - A_SOOT), crust);
  c *= 1.0 + A_EDGE * near * (smoothstep(0.86, 0.95, fy) - smoothstep(0.14, 0.05, fy));
#endif
  return c;
}
// render: the same bedding and crust, softer, with no blocks
vec3 agedRender(vec3 c, vec2 p) {
#if FACADE_DETAIL > 0
  c *= 1.0 + 1.4 * A_MOTTLE * (vnoise(p / vec2(3.0, 1.4)) - 0.5);
  c *= 1.0 + vec3(1.0, 0.2, -1.0) * (2.0 * A_HUE * (vnoise(p / 4.3 + 11.0) - 0.5));
#endif
#if FACADE_DETAIL > 1
  c *= 1.0 - 0.6 * A_SOOT * smoothstep(A_SOOT_COVER, A_SOOT_COVER + 0.25, vnoise(p / vec2(4.0, 7.0) + 31.0));
#endif
  return c;
}
// dressed limestone for the pale surfaces of a monument (BUGS 8): courses, staggered joints, a tone per block
// and faint veins, all in world metres so every landmark is cut from the same stone
vec3 dressed(vec3 c, vec3 n) {
  float lum = dot(c, vec3(0.3, 0.59, 0.11));
  float sat = max(c.r, max(c.g, c.b)) - min(c.r, min(c.g, c.b));
  float pale = smoothstep(0.55, 0.75, lum) * (1.0 - smoothstep(0.1, 0.22, sat));
  if (pale <= 0.0) return c;
  vec3 an = abs(n);
  float along = an.x > an.z ? vWorld.z : vWorld.x;
  float y = vWorld.y;
  vec2 pl = vWorld.xz;
  float tone = 1.0;
  float joint = 0.0;
  vec2 blk = vec2(0.0);
  float fy = 0.5;
  if (an.y < 0.7) {
    float row = floor(y / 0.55);
    float u = along / 1.1 + 0.5 * mod(row, 2.0);
    // how far from the middle of its block, up and along: a joint is the last 1.5 cm of a block's edge
    float dy = abs(fract(y / 0.55) - 0.5) * 0.55;
    float du = abs(fract(u) - 0.5) * 1.1;
    float edge = max(smoothstep(0.255, 0.268, dy), smoothstep(0.535, 0.548, du));
    // gone by 70 m, where a joint would only shimmer
    joint = edge * (1.0 - smoothstep(35.0, 70.0, vDepth));
    tone = 0.97 + 0.06 * hash2(vec2(row, floor(u)));
    pl = vec2(along, y);
    blk = vec2(row, floor(u));
    fy = fract(y / 0.55);
  }
  float vein = vnoise(pl * 1.7) * 0.6 + vnoise(pl * 6.0) * 0.4;
  // white still, but stone: a touch warm (Paris is built of a cream limestone), with the texture in the tone
  vec3 lime = c * vec3(1.0, 0.985, 0.955) * tone * (0.975 + 0.05 * vein);
  lime *= 1.0 - 0.16 * joint;
  lime = aged(lime, pl, blk, fy, (1.0 - smoothstep(35.0, 70.0, vDepth)) * step(an.y, 0.7));
  return mix(c, lime, pale);
}

// ---- the landmark surface library (SURFACES in cartoon-material.ts): each a procedural pattern in world metres
// along the face, so every building is cut from the same brick and stone. Detail fades with distance, where it
// would only shimmer. NOTE no semicolons in comments here.
float nearFade(float a, float b) { return 1.0 - smoothstep(a, b, vDepth); }
// how much of this fragment is a lit room after dark (set by surfaceLook, applied after the lighting, which a
// lamp does not obey)
float gEmit = 0.0;
vec2 faceCoords(vec3 n) {
  if (abs(n.y) > 0.7) return vWorld.xz;
  vec2 t = normalize(vec2(-n.z, n.x));
  return vec2(dot(vWorld.xz, t), vWorld.y);
}
vec3 skyReflect(vec3 n) {
  vec3 r = reflect(normalize(vView), n);
  // the sky above the horizon, the city below it: a dark band of buildings, then the street
  vec3 skyTop = skyColour * 1.15;
  vec3 skyLow = mix(skyColour, fogColour, 0.6) * 1.1;
  vec3 sky = mix(skyLow, skyTop, clamp(r.y * 1.6, 0.0, 1.0));
  float city = smoothstep(0.12, -0.02, r.y);
  vec3 townband = mix(vec3(0.34, 0.35, 0.37), vec3(0.2, 0.21, 0.23), clamp(-r.y * 3.0, 0.0, 1.0));
  vec3 col = mix(sky, townband, city);
  // the sun's glint
  float g = pow(max(dot(r, -normalize(sunDir)), 0.0), 60.0);
  return col + sunColour * g * 1.4;
}
// one mirror tile of the MIRROR surface (18): its own tilt about the face, polished or matt
vec3 mirrorTile(vec2 cell, vec3 n, vec3 tt, vec3 bt, vec3 c) {
  float r1 = hash2(cell);
  float r2 = hash2(cell + 7.0);
  float r3 = hash2(cell + 23.0);
  vec3 nb = normalize(n + tt * (r1 - 0.5) * 0.8 + bt * (r2 - 0.5) * 0.8);
  float polished = step(0.64, r3);
  vec3 matt = c * (0.5 + 0.6 * r1);
  return mix(matt, skyReflect(nb) * 0.8, polished * 0.92);
}
// HIDE (surface 24): wrap, rim share, gloss for wet (dark) and dry (pale) coats, mottle
#define H_WRAP 0.4
#define H_RIM 0.35
#define H_SHINE 24.0
#define H_SPEC_WET 0.35
#define H_SPEC_DRY 0.06
#define H_MOTTLE 0.06
// ---- LOUVRE (owner, 2026-12-10: "covered in a unique, intricate stone work pattern"): surface 1 ASHLAR with uv.x below
// -5000, the palace's own stone, from louvre-palace.ts stonework(), which says per face what it is and how big. kind 0 a
// plain wall (fine ashlar in long courses), 1 a rustication band (vermiculated, a smooth margin, chamfered), 2 a panel's
// sunk field (rinceaux), 3 a boss (a rosette), 4 trim (moulded edges, a running frieze of scrolls or egg-and-dart on a
// long band, scrollwork deep in a big face). Each is a height field, 1 the face and 0 the deepest cut, lit through gBump
// (main bends the smooth part of the sun with it) and darkened in its hollows. Carving fades out over LV_NEAR..LV_FAR.
#define LV_COURSE 0.42      // ashlar course height, m
#define LV_BLOCK 1.3        // mean block length, m
#define LV_JOINT 0.008      // a joint's half width, m
#define LV_JOINT_DARK 0.12  // a joint's own darkening, close to (a Louvre joint is a hairline)
#define LV_DEPTH 0.03       // relief depth the light sees, m per unit of height
#define LV_CAVITY 0.42      // the deepest hollow is this much darker
#define LV_FIELD 0.5        // a panel's sunk ground under its carving (0 would be as dark as the deepest cut)
#define LV_NEAR 22.0
#define LV_FAR 75.0
#define LV_VERM 0.055       // vermiculation scale, m
#define LV_SCROLL 0.62      // rinceau period along a band, m
#define LV_EGG 0.22         // egg-and-dart period, m
#define LV_TONE 0.035       // a block's own tone, full range
#define LV_MOTTLE 0.08      // bedding in the stone, full range
#define LV_WALL_BUMP 0.3    // how much of the joints' relief the light sees (all of it striped the walls)
#define LV_SPECK 0.07       // the shell pits of the Lutetian limestone, darker by this
vec3 gBump = vec3(0.0);
float lvGroove(float d, float c, float w) { return 1.0 - smoothstep(0.0, w, abs(d - c)); }
float lvBead(float d, float c, float w) { float x = (d - c) / w; return sqrt(max(0.0, 1.0 - x * x)); }
// a scroll: an Archimedean spiral round o out to R, turning by tw (+1 or -1), its stroke w wide, an eye at its heart
float lvSpiral(vec2 q, vec2 o, float R, float w, float tw) {
  vec2 d = q - o;
  float r = length(d);
  float k = R / 2.3;
  float ph = fract(tw * atan(d.y, d.x) / 6.2832 - r / k);
  float s = 1.0 - smoothstep(0.35 * w, 0.6 * w, abs(ph - 0.5) * k);
  float eye = 1.0 - smoothstep(0.7 * w, 1.1 * w, r);
  return max(s * (1.0 - smoothstep(0.85 * R, R, r)), eye);
}
// a running scroll along x (period P) in a strip y in [-hh, hh]: a waving stem, a scroll off it each half wave, alternately
// above and below, and a leaf where each scroll leaves the stem
float lvRinceau(vec2 q, float P, float hh) {
  float x = q.x / P;
  float cell = floor(x);
  float sd = mod(cell, 2.0) < 0.5 ? 1.0 : -1.0;
  float sy = 0.4 * hh * sin(3.1416 * x);
  float slope = 0.4 * hh * 3.1416 / P * cos(3.1416 * x);
  float w = clamp(0.09 * hh, 0.012, 0.05);
  float stem = 1.0 - smoothstep(0.5 * w, w, abs(q.y - sy) / sqrt(1.0 + slope * slope));
  float R = min(0.42 * P, 0.62 * hh);
  float sc = lvSpiral(q, vec2((cell + 0.55) * P, -sd * 0.38 * hh), R, w, sd);
  vec2 lf = (q - vec2((cell + 0.2) * P, sy - sd * 0.25 * hh)) / vec2(0.22 * P, 0.12 * hh + 0.01);
  float leaf = sqrt(max(0.0, 1.0 - dot(lf, lf))) * (0.75 + 0.25 * sin(lf.x * 9.0));
  return max(max(stem * 0.85, sc), leaf * 0.9);
}
float lvAshlar(vec2 p) {
  float row = floor(p.y / LV_COURSE);
  float L = LV_BLOCK * (0.7 + 0.6 * hash2(vec2(row, 3.1)));
  float u = p.x / L + hash2(vec2(row, 9.7));
  float fy = fract(p.y / LV_COURSE);
  float dy = min(fy, 1.0 - fy) * LV_COURSE;
  float dx = min(fract(u), 1.0 - fract(u)) * L;
  return smoothstep(0.0, LV_JOINT, min(dx, dy));
}
// the height of kind k at q (the face's own metres from its bottom left), p (world face metres, for patterns that run on
// across faces), the face sz (W, H)
float lvHeight(float k, vec2 q, vec2 p, vec2 sz) {
  float m = min(min(q.x, sz.x - q.x), min(q.y, sz.y - q.y));
  if (k < 0.5) return lvAshlar(p);
  if (k < 1.5) {
    float L = 1.15;
    float u = (q.x + hash2(vec2(floor(p.y / 0.6), 4.0)) * L) / L;
    m = min(m, min(fract(u), 1.0 - fract(u)) * L);
    vec2 w = q / LV_VERM;
    float f = vnoise(w) * 0.65 + vnoise(w * 2.3 + 5.0) * 0.35;
    float worms = smoothstep(0.08, 0.2, abs(fract(f * 3.0) - 0.5));
    return smoothstep(0.0, 0.015, m) * mix(1.0, 0.3 + 0.7 * worms, smoothstep(0.03, 0.045, m));
  }
  if (k < 2.5) {
    vec2 c = q - 0.5 * sz;
    float h = sz.y > sz.x ? lvRinceau(vec2(q.y, c.x), clamp(0.95 * sz.x, 0.35, 0.9), 0.45 * sz.x) : lvRinceau(vec2(q.x, c.y), clamp(0.95 * sz.y, 0.35, 0.9), 0.45 * sz.y);
    return mix(LV_FIELD, 1.0, h) * smoothstep(0.0, 0.03, m) + (1.0 - smoothstep(0.0, 0.03, m));
  }
  if (k < 3.5) {
    vec2 c = (q - 0.5 * sz) / (0.5 * max(min(sz.x, sz.y), 0.05));
    float r = length(c);
    float a = atan(c.y, c.x);
    float pet = 0.5 + 0.42 * abs(cos(a * 4.0));
    float rose = (1.0 - smoothstep(pet - 0.12, pet, r)) * (0.55 + 0.45 * abs(cos(a * 8.0)) * r);
    return max(0.2 + 0.8 * rose, 1.0 - smoothstep(0.16, 0.22, r));
  }
  // trim: a moulded edge (chamfer, groove, bead, groove) and inside it a frieze or scrollwork
  float h = 0.8 + 0.2 * smoothstep(0.0, 0.02, m) - 0.35 * lvGroove(m, 0.05, 0.012) + 0.25 * lvBead(m, 0.1, 0.028) - 0.3 * lvGroove(m, 0.155, 0.012);
  float inner = smoothstep(0.17, 0.2, m);
  if (sz.y < 1.3 && sz.x > 2.5 * sz.y && sz.y > 0.3) {
    float zh = sz.y - 0.4;
    float fr;
    if (zh < 0.32) {
      vec2 e = vec2(fract(p.x / LV_EGG) - 0.5, (q.y - 0.5 * sz.y) / max(zh, 0.05));
      float egg = sqrt(max(0.0, 1.0 - dot(e / vec2(0.3, 0.4), e / vec2(0.3, 0.4))));
      float shell = lvGroove(length(e / vec2(0.3, 0.4)), 1.18, 0.12);
      float dart = (1.0 - smoothstep(0.02, 0.05, abs(abs(e.x) - 0.5))) * (1.0 - smoothstep(0.2, 0.45, e.y + 0.1));
      fr = max(max(egg, shell * 0.8), dart * 0.8);
    } else {
      fr = lvRinceau(vec2(p.x, q.y - 0.5 * sz.y), LV_SCROLL * max(1.0, zh * 1.4), 0.5 * zh);
    }
    h = mix(h, mix(0.2, 1.0, fr), inner);
  } else if (m > 0.35) {
    vec2 g = q / 0.9;
    vec2 cl = floor(g);
    float tw = mod(cl.x + cl.y, 2.0) < 0.5 ? 1.0 : -1.0;
    h = mix(0.25, 1.0, lvSpiral(fract(g), vec2(0.5), 0.47, 0.06, tw)) * smoothstep(0.35, 0.4, m) + h * (1.0 - smoothstep(0.35, 0.4, m));
  }
  return h;
}
vec3 louvre(vec3 c, vec3 n, vec2 p) {
  float k = ceil(-vUV.x / 10000.0) - 1.0;
  float A = vUV.x + (k + 1.0) * 10000.0;
  float wd = floor(A / 100.0 + 0.0005);
  float hd = floor(vUV.y / 100.0 + 0.0005);
  vec2 q = vec2(A - 100.0 * wd, vUV.y - 100.0 * hd);
  vec2 sz = vec2(wd, hd) * 0.1;
  bool vert = abs(n.y) < 0.7;
  // the stone itself: bedding, a tone per block, the odd pale replacement, the shell pits close to
  float row = floor(p.y / LV_COURSE);
  vec2 blk = vec2(row, floor(p.x / LV_BLOCK + hash2(vec2(row, 9.7))));
  c *= 1.0 - LV_SPECK * step(0.92, hash2(floor(p * 40.0))) * nearFade(5.0, 14.0);
  // (not aged(): the Louvre was cleaned, no crust, just a quiet tone per block and the bedding)
  c *= 1.0 + LV_TONE * (hash2(blk + 7.3) - 0.5) * nearFade(25.0, 80.0);
  c *= 1.0 + LV_MOTTLE * (vnoise(p / vec2(2.4, 0.9)) * 0.6 + vnoise(p / vec2(0.7, 0.3)) * 0.4 - 0.5);
  float fd = nearFade(LV_NEAR, LV_FAR);
  // past the carving, each kind's mean: hollows read as a darker tone
  float mean = k < 0.5 ? 1.0 : k < 1.5 ? 0.82 : k < 2.5 ? 0.75 : k < 3.5 ? 0.7 : 0.9;
  if (fd <= 0.0 || !vert) return c * (1.0 - LV_CAVITY * (1.0 - mean) * (vert ? 1.0 : 0.0));
  const float E = 0.006;
  float h = lvHeight(k, q, p, sz);
  float hu = lvHeight(k, q + vec2(E, 0.0), p + vec2(E, 0.0), sz);
  float hv = lvHeight(k, q + vec2(0.0, E), p + vec2(0.0, E), sz);
  // joints fade sooner than carving (they are a centimetre wide)
  float jf = k < 0.5 ? 0.5 * nearFade(8.0, 26.0) : 1.0;
  vec2 t2 = normalize(vec2(-n.z, n.x));
  vec3 T = vec3(t2.x, 0.0, t2.y);
  vec2 sl = (vec2(hu, hv) - h) / E * LV_DEPTH * fd * (k < 0.5 ? LV_WALL_BUMP * jf : 1.0);
  gBump = normalize(n - sl.x * T - sl.y * vec3(0.0, 1.0, 0.0)) - n;
  float cav = mix(1.0 - LV_CAVITY * (1.0 - mean), 1.0 - LV_CAVITY * (1.0 - h) * (k < 0.5 ? LV_JOINT_DARK / LV_CAVITY * 2.0 * jf : 1.0), fd);
  return c * cav;
}
vec3 surfaceLook(vec3 c, vec3 n, float sid) {
  vec2 p = faceCoords(n);
  float vert = abs(n.y) < 0.7 ? 1.0 : 0.0;
  if (sid > 23.5) {
    // 24 HIDE: an animal's skin or coat (the sea lions). A faint mottle in world metres so a body is not plastic; its
    // light is the soft MARINE wrap, set in main(). Tunables: H_ there.
    return c * (1.0 + 2.0 * H_MOTTLE * (vnoise(vWorld.xz * 3.0 + vWorld.y * 2.0) - 0.5));
  }
  if (sid > 22.5) return c;   // 23 NET: its see-through is the discard in main()
  if (sid > 21.5) {
    // 22 SETTS: granite cobbles, the château terraces of Saint-Cloud (owner, 2026-11-04: "everything in the allées area
    // seems to be cobblestone"). Stones SETT_W x SETT_D in staggered courses, each its own tone of the colour given, a
    // dark sandy joint between, the tops domed a little. Past 30-90 m the joints go and only the mean is left.
    // 15 cm square, the size the road's cobblestone page paints (tools/roadgen/paint.py), so a cobbled stair ramp and the
    // cobbled street it leaves read as one paving (2026-12-07, Montmartre)
    const float SETT_W = 0.15, SETT_D = 0.15;
    vec2 q = vec2(p.x / SETT_W, p.y / SETT_D);
    q.x += 0.5 * mod(floor(q.y), 2.0);
    vec2 cell = floor(q);
    vec2 f = fract(q) - 0.5;
    float joint = smoothstep(0.38, 0.47, max(abs(f.x) * 0.93, abs(f.y)));
    float tone = 0.78 + 0.4 * hash2(cell + 3.0);
    float dome = 1.0 - 0.18 * dot(f, f);
    vec3 col = mix(c * tone * dome, c * 0.42, joint);
    return mix(c, col, nearFade(30.0, 90.0));
  }
  if (sid > 20.5) {
    // 21 LOCKS: the Pont des Arts's railings hung with love padlocks (owner, 2026-11-03: "they're really tiny"). Locks about
    // 5 cm across in staggered rows, overlapping, mostly brass, steel and rust and one in six a bright colour, with the dark
    // of the mesh between. The colour given is the mean, which is all that is left past 25-70 m.
    vec2 q = vec2(p.x / 0.05, p.y / 0.042);
    q.x += 0.5 * mod(floor(q.y), 2.0);
    vec2 cell = floor(q);
    vec2 f = fract(q) - 0.5;
    vec2 jit = vec2(hash2(cell + 7.0), hash2(cell + 13.0)) - 0.5;
    f -= jit * 0.25;
    float body = 1.0 - smoothstep(0.36, 0.46, max(abs(f.x) * 1.05, abs(f.y + 0.06) * 1.25));
    float r = hash2(cell + 29.0);
    float k = hash2(cell + 53.0);
    vec3 brass = mix(vec3(0.74, 0.6, 0.32), vec3(0.85, 0.74, 0.46), k);
    vec3 steel = vec3(0.64, 0.65, 0.66) * (0.8 + 0.3 * k);
    vec3 rust = mix(vec3(0.42, 0.3, 0.2), vec3(0.55, 0.42, 0.3), k);
    vec3 bright = k < 0.2 ? vec3(0.78, 0.18, 0.16) : k < 0.4 ? vec3(0.9, 0.5, 0.62) : k < 0.6 ? vec3(0.22, 0.38, 0.72) : k < 0.8 ? vec3(0.26, 0.56, 0.3) : vec3(0.92, 0.88, 0.8);
    vec3 lock = r < 0.45 ? brass : r < 0.7 ? steel : r < 0.84 ? rust : bright;
    lock *= 0.85 + 0.3 * (0.5 - f.y);
    vec3 col = mix(c * 0.35, lock, body);
    return mix(c, col, nearFade(25.0, 70.0));
  }
  if (sid > 19.5) {
    // 20 TESSERA: the Philharmonie's forecourt and ramps (owner, 2026-11-03: "NOT metal, a unique multishade tessellation of
    // tiles ... similar colours"). Irregular stone tiles about 0.55 m across, most of them the pale colour given, one in
    // four a mid grey and one in ten a dark grey, with a thin joint between. Past 40-110 m the joints go and the tiles
    // soften toward the mean.
    vec2 q = p / 0.55;
    vec2 cell = floor(q);
    float best = 9.0;
    float second = 9.0;
    vec2 pick = vec2(0.0);
    for (float dx = -1.0; dx < 1.5; dx += 1.0) {
      for (float dz = -1.0; dz < 1.5; dz += 1.0) {
        vec2 o = cell + vec2(dx, dz);
        vec2 at = o + vec2(hash2(o), hash2(o + 17.0));
        float d = length(q - at);
        if (d < best) { second = best; best = d; pick = o; } else if (d < second) { second = d; }
      }
    }
    float r = hash2(pick + 41.0);
    float tone = r < 0.65 ? 0.96 + 0.08 * hash2(pick + 3.0) : r < 0.9 ? 0.72 + 0.1 * hash2(pick + 5.0) : 0.5;
    float joint = 1.0 - smoothstep(0.04, 0.1, second - best);
    float near = nearFade(40.0, 110.0);
    vec3 tile = c * tone * (1.0 - 0.28 * joint);
    return mix(c * 0.9, tile, near);
  }
  if (sid > 18.5) {
    // 19 MOUCHARABIEH: the Institut du monde arabe's south front (Nouvel, 1987). One quad is one square aluminium
    // panel, its uv the panel's own 0..1 (floor(vUV) says which panel). A central iris in a square frame; round it, on
    // a grid of seven cells, eight middling diaphragms (the corners and the axes of the second ring) and a border of
    // small ones; thin bars between the cells; dark glass behind every aperture. Each panel's irises stand at their own
    // opening (the real ones follow the light). The small ones and the bars go first with distance, so from afar a panel
    // is a pale square with one dark dot, which is what the photographs show.
    vec2 id = floor(vUV + 0.001);
    vec2 q = fract(vUV);
    vec2 d = abs(q - 0.5);
    float sq = max(d.x, d.y);
    float open = 0.8 + 0.4 * hash2(id);
    float near = nearFade(45.0, 150.0);
    float mid = nearFade(110.0, 320.0);
    vec3 dark = vec3(0.1, 0.14, 0.19);
    float big = 1.0 - smoothstep(0.15 * open, 0.165 * open, length(q - 0.5));
    float frameSq = step(abs(sq - 0.214), 0.016) * mid;
    vec2 g = q * 7.0;
    vec2 cell = floor(g);
    vec2 f = fract(g) - 0.5;
    vec2 cd = abs(cell - 3.0);
    float ring = max(cd.x, cd.y);
    float centre = step(ring, 1.5);
    float medium = step(1.5, ring) * step(ring, 2.5) * max(step(1.5, min(cd.x, cd.y)), step(min(cd.x, cd.y), 0.5));
    float rad = min(mix(0.22, 0.34, medium) * open, 0.35);
    float rr = length(f);
    float show = (1.0 - centre) * mix(near, mid, medium);
    float hole = (1.0 - smoothstep(rad - 0.05, rad + 0.05, rr)) * show;
    float lip = (1.0 - smoothstep(rad + 0.04, rad + 0.1, rr)) * show;
    float bars = step(0.45, max(abs(f.x), abs(f.y))) * (1.0 - centre) * near;
    float frame = step(0.47, sq);
    vec3 m = c * (0.96 + 0.08 * hash2(id + 3.0));
    m = mix(m, c * 1.12, lip);
    m = mix(m, c * 0.82, bars);
    m = mix(m, c * 1.2, frameSq);
    m = mix(m, c * 0.88, frame);
    float aperture = max(hole, big);
    m = mix(m, dark, aperture);
    // the glass skin in front of the panels: a little of the sky at a glance
    float facing = max(dot(n, -normalize(vView)), 0.0);
    m = mix(m, skyReflect(n), (0.1 + 0.35 * pow(1.0 - facing, 3.0)) * 0.35);
    // the rooms lit behind the irises after dark
    gEmit = aperture * night * 0.6;
    return m;
  }
  if (sid > 17.5) {
    // 18 MIRROR TILES: the Philharmonie's cladding (owner, 2026-11-03: "small mirror-like tiles. because of the angles,
    // for any viewer, some are bright and some are dark"). Tiles of about 0.45 m, each hung at its own tilt, a third of
    // them polished and the rest matt: for any eye the polished ones that happen to face the sky or the sun flash pale
    // while their neighbours stay dark, and the pattern moves with the eye. Far off, where a tile is a pixel, the same
    // game is played with 1.4 m patches, blended in as the fine ones fade, and beyond that the face settles to a sheen.
    vec3 tt = abs(n.y) > 0.7 ? vec3(1.0, 0.0, 0.0) : normalize(vec3(-n.z, 0.0, n.x));
    vec3 bt = cross(n, tt);
    float near = nearFade(70.0, 180.0);
    float mid = nearFade(260.0, 700.0);
    vec3 fine = mirrorTile(floor(p / 0.45), n, tt, bt, c);
    vec3 coarse = mirrorTile(floor(p / 1.4) + 101.0, n, tt, bt, c);
    float facing = max(dot(n, -normalize(vView)), 0.0);
    vec3 mean = mix(c * 0.9, skyReflect(n) * 0.6, 0.3 + 0.3 * pow(1.0 - facing, 2.0));
    return mix(mean, mix(coarse, fine, near), max(near, mid * 0.85));
  }
  if (sid > 16.5) {
    // 17 BLOSSOM: a bed of flowers, its colour the bloom's, in a cell of about 22 cm: a plant to a cell, most with a bloom on the leaf.
    // Far off, the mix of the two. (After the museum's parterre carpet, courtyard_visualizer/garden.js)
    vec2 q = p / 0.22;
    vec2 cell = floor(q);
    float best = 9.0;
    float pick = 0.0;
    for (float dx = -1.0; dx < 1.5; dx += 1.0) {
      for (float dz = -1.0; dz < 1.5; dz += 1.0) {
        vec2 o = cell + vec2(dx, dz);
        vec2 at = o + vec2(hash2(o), hash2(o + 17.0));
        float d = length(q - at);
        if (d < best) { best = d; pick = hash2(o + 41.0); }
      }
    }
    vec3 leaf = vec3(0.045, 0.1, 0.035) * (0.7 + 0.7 * vnoise(p * 7.0));
    float bloom = (1.0 - smoothstep(0.34, 0.5, best)) * step(0.22, pick);
    vec3 near = mix(leaf, c * (0.8 + 0.5 * pick), bloom);
    vec3 far = mix(leaf, c, 0.62) * (0.85 + 0.3 * vnoise(p * 0.9));
    return mix(far, near, nearFade(25.0, 80.0));
  }
  if (sid > 15.5) {
    // 16 CLIPPED: box and yew and pleached lime. Big bright clumps and dark cavities carry it from afar, small leaves up close: anything
    // finer than a clump only shimmers away. (The museum's boxwood recipe, courtyard_visualizer/garden.js)
    // (in world space, height folded in: a clipped side's normal leans upward to take the light, and would read as a top, in streaks)
    vec2 w = vWorld.xz + vWorld.y * vec2(0.83, 0.57);
    float clump = vnoise(w * 0.8 + 3.0) * 0.55 + vnoise(w * 2.1) * 0.45;
    float cavity = smoothstep(0.58, 0.8, vnoise(w * 4.3 + 11.0));
    float small = vnoise(w * 11.0) * 0.55 + vnoise(w * 27.0) * 0.45;
    float tip = smoothstep(0.72, 0.86, vnoise(w * 19.0 + 5.0));
    float fine = nearFade(30.0, 110.0);
    float tone = 0.58 + 0.9 * clump - 0.42 * cavity + fine * (0.6 * (small - 0.5) + 0.3 * tip);
    return c * tone;
  }
  if (sid < 1.5) {
    if (vUV.x < -5000.0) return louvre(c, n, p);
    // 1 ASHLAR: dressed stone blocks, 1.1 x 0.55 m
    float row = floor(p.y / 0.55);
    float u = p.x / 1.1 + 0.5 * mod(row, 2.0);
    float edge = max(smoothstep(0.455, 0.49, abs(fract(p.y / 0.55) - 0.5)), smoothstep(0.475, 0.498, abs(fract(u) - 0.5))) * vert;
    float tone = 0.95 + 0.1 * hash2(vec2(row, floor(u)));
    float vein = vnoise(p * 1.7) * 0.6 + vnoise(p * 6.0) * 0.4;
    return aged(c * tone * (0.97 + 0.06 * vein) * (1.0 - 0.18 * edge * nearFade(35.0, 70.0)), p, vec2(row, floor(u)), fract(p.y / 0.55), nearFade(35.0, 70.0) * vert);
  }
  if (sid < 2.5) {
    // 2 BRICK: running bond, 0.24 x 0.086 m courses, each brick its own tone
    float row = floor(p.y / 0.086);
    float u = p.x / 0.24 + 0.5 * mod(row, 2.0);
    float mortar = max(step(0.4, abs(fract(p.y / 0.086) - 0.5)), step(0.455, abs(fract(u) - 0.5))) * vert;
    float tone = 0.84 + 0.28 * hash2(vec2(row, floor(u)));
    float near = nearFade(18.0, 40.0);
    vec3 b = c * mix(0.97, tone, near);
    // farther off, the courses as a faint banding, then nothing
    b *= 1.0 - 0.05 * (1.0 - near) * nearFade(40.0, 90.0) * step(0.3, abs(fract(p.y / 0.35) - 0.5));
    return mix(b, vec3(0.7, 0.68, 0.63), mortar * 0.8 * near);
  }
  if (sid < 3.5) {
    // 3 GRANITE: polished panels 1.5 x 0.9 m, speckled, a little of the sky in them
    float edge = max(step(0.485, abs(fract(p.y / 0.9) - 0.5)), step(0.49, abs(fract(p.x / 1.5) - 0.5))) * vert * nearFade(30.0, 60.0);
    float speck = (hash2(floor(p * 40.0)) - 0.5) * 0.16 * nearFade(8.0, 20.0);
    float tone = 0.94 + 0.1 * hash2(floor(vec2(p.x / 1.5, p.y / 0.9)));
    vec3 g = c * (tone + speck) * (1.0 - 0.25 * edge);
    float fres = pow(1.0 - max(dot(n, -normalize(vView)), 0.0), 3.0) * 0.35;
    return mix(g, skyReflect(n) * 0.8, fres);
  }
  if (sid < 4.5) {
    // 4 TERRACOTTA: glazed blocks 0.6 x 0.45 m, fine joints, a glaze sheen
    float edge = max(step(0.47, abs(fract(p.y / 0.45) - 0.5)), step(0.475, abs(fract(p.x / 0.6 + 0.5 * mod(floor(p.y / 0.45), 2.0)) - 0.5))) * vert * nearFade(20.0, 45.0);
    float tone = 0.96 + 0.07 * hash2(floor(vec2(p.x / 0.6, p.y / 0.45)));
    vec3 t = c * tone * (1.0 - 0.12 * edge);
    float fres = pow(1.0 - max(dot(n, -normalize(vView)), 0.0), 4.0) * 0.22;
    return mix(t, skyReflect(n), fres);
  }
  if (sid < 5.5) {
    // 5 CONCRETE: precast panels 3 x 1.8 m, weathering streaks run down from the joints
    float edge = max(step(0.49, abs(fract(p.y / 1.8) - 0.5)), step(0.492, abs(fract(p.x / 3.0) - 0.5))) * vert * nearFade(40.0, 80.0);
    float streak = vnoise(vec2(p.x * 2.5, p.y * 0.15)) * vert;
    float blot = vnoise(p * 0.6);
    return c * (0.9 + 0.08 * blot) * (1.0 - 0.1 * streak) * (1.0 - 0.2 * edge);
  }
  if (sid < 6.5) {
    // 6 GLASS: the sky and the city in it, more at a glancing angle, and lit rooms after dark
    float facing = max(dot(n, -normalize(vView)), 0.0);
    float fres = 0.3 + 0.6 * pow(1.0 - facing, 3.0);
    vec3 refl = skyReflect(n);
    // each pane a slightly different tilt: a checker of brightness breaks the mirror up
    vec2 cell = floor(vec2(p.x / 1.5, p.y / 3.6));
    float tilt = 0.9 + 0.2 * hash2(cell);
    vec3 g = mix(c, refl * tilt, fres);
    // after dark about a third of the rooms are lit, each its own warmth, a few cool office white. The room is
    // the builder's cell: its uv counts bays along and floors up (tower.ts), so a pane lights whole
    vec2 room = floor(vUV + 0.001) + floor(n.xz * 7.0) * 13.0;
    gEmit = step(0.64, hash2(room + 17.0)) * night * vert * 0.9;
    return g;
  }
  if (sid < 7.5) {
    // 7 METAL: standing-seam panels 0.6 m wide, a sheen that moves with the eye
    float seam = step(0.46, abs(fract(p.x / 0.6) - 0.5)) * vert * nearFade(20.0, 45.0);
    float facing = max(dot(n, -normalize(vView)), 0.0);
    vec3 m = c * (0.92 + 0.12 * facing) * (1.0 - 0.2 * seam);
    return mix(m, skyReflect(n), 0.18 * pow(1.0 - facing, 2.0));
  }
  if (sid < 8.5) {
    // 8 STUCCO: a fine trowelled noise and broader patches of repair and weather
    float grain = (vnoise(p * 9.0) - 0.5) * 0.08 * nearFade(15.0, 35.0) + (vnoise(p * 1.3) - 0.5) * 0.06;
    return agedRender(c * (1.0 + grain), p);
  }
  if (sid < 9.5) {
    // 9 COPPER: verdigris with dark streaks run down it
    float streak = vnoise(vec2(p.x * 4.0, p.y * 0.3));
    float blotch = vnoise(p * 2.0);
    return mix(c, c * vec3(0.55, 0.62, 0.6), 0.35 * streak) * (0.92 + 0.12 * blotch);
  }
  if (sid < 10.5) {
    // 10 ROOF TILE: rows of scalloped tiles, 0.3 m, a tone per tile
    float row = floor(p.y / 0.3);
    float u = p.x / 0.25 + 0.5 * mod(row, 2.0);
    float shade = smoothstep(0.0, 0.3, fract(p.y / 0.3)) * 0.2 + 0.8;
    return c * shade * (0.9 + 0.2 * hash2(vec2(row, floor(u)))) * mix(1.0, 0.95, nearFade(20.0, 50.0));
  }
  if (sid > 14.5) {
    // 15 PANEL: reflective metal rainscreen cladding, flat panels 1.5 x 1.65 m (two to a storey) on open joints. Unlike
    // METAL it is half mirror: the sky, the town and the sun are in it head-on, not only at a glance. Each panel is hung
    // a little out of true (oil-canning), so its neighbours catch different bits of sky and the wall reads as a
    // patchwork of brighter and darker panels rather than one painted sheet. What it reflects is tinted by the colour
    // given, as a coloured metal is, so a silver one goes the colour of the sky.
    vec2 cell = floor(vec2(p.x / 1.5, p.y / 1.65));
    vec2 q = vec2(fract(p.x / 1.5), fract(p.y / 1.65));
    float near = nearFade(25.0, 60.0);
    float joint = max(step(0.97, q.x), step(0.972, q.y)) * vert * near;
    vec3 tangent = vec3(-n.z, 0.0, n.x);
    vec3 nb = normalize(n + tangent * (hash2(cell) - 0.5) * 0.16 * vert + vec3(0.0, (hash2(cell + 7.0) - 0.5) * 0.14 * vert, 0.0));
    float facing = max(dot(n, -normalize(vView)), 0.0);
    float fres = 0.42 + 0.4 * pow(1.0 - facing, 3.0);
    float lum = max(dot(c, vec3(0.3, 0.59, 0.11)), 0.05);
    vec3 refl = skyReflect(nb) * mix(vec3(1.0), c / lum, 0.6) * (0.75 + 0.5 * lum);
    // a pale panel keeps its colour and only sheens: it is the darker metals that go to mirror
    vec3 m = mix(c * (0.96 + 0.08 * hash2(cell + 3.0)), refl, fres * mix(1.0, 0.22, smoothstep(0.45, 0.8, lum)));
    return m * (1.0 - 0.4 * joint);
  }
  if (sid > 13.5) {
    // 14 PLANKS: a timber deck — boards 0.22 m wide with a dark gap between, each its own tone of weathered wood, butt
    // joints staggered every 2.4 m (owner, 2026-10-18: "the planks should be visibly wood planks not uniform")
    float row = floor(p.y / 0.22);
    float along = p.x + hash2(vec2(row, 3.1)) * 2.4;
    float seg = floor(along / 2.4);
    float tone = 0.78 + 0.34 * hash2(vec2(row, seg));
    float gap = smoothstep(0.0, 0.06, fract(p.y / 0.22)) * smoothstep(0.0, 0.015, fract(along / 2.4));
    float grain = 0.94 + 0.06 * sin(along * 9.0 + row * 2.3);
    return c * mix(1.0, tone * grain * (0.55 + 0.45 * gap), nearFade(30.0, 90.0));
  }
  if (sid > 12.5) {
    // 13 FOLIAGE: ivy and creepers (render/landmarks/ivy.ts) — overlapping leaves about 0.12 m, dark gaps between them,
    // a lighter, yellower face to each leaf, broad clumps of tone; the leaves fade to the clumps with distance
    vec2 q = p + vec2(vnoise(p * 1.1), vnoise(p * 1.1 + 7.3)) * 0.5;
    float leaf = vnoise(q * 9.0);
    float sheen = vnoise(q * 21.0 + 3.1);
    float clump = vnoise(p * 0.8 + 2.7);
    float near = nearFade(12.0, 32.0);
    float gap = smoothstep(0.34, 0.12, leaf) * near;
    vec3 tint = mix(c * vec3(0.84, 1.0, 0.86), c * vec3(1.14, 1.1, 0.82), clump);
    return tint * (0.86 + (0.3 * sheen + 0.16 * leaf - 0.23) * near) * (1.0 - 0.5 * gap);
  }
  if (sid > 11.5) {
    // 12 ROCK: the photographed rock (render/rock-material.ts), from the three axes by the normal, a texture every 4 m
    // and again at a third of the scale, cooled to greywacke grey and tinted by the colour given
    vec3 w = pow(abs(n), vec3(4.0));
    w /= (w.x + w.y + w.z);
    vec3 q = vWorld / 4.0;
    vec3 r = texture2D(rockTex, q.zy).rgb * w.x + texture2D(rockTex, q.xz).rgb * w.y + texture2D(rockTex, q.xy).rgb * w.z;
    vec3 q2 = vWorld / 13.0 + 0.37;
    vec3 r2 = texture2D(rockTex, q2.zy).rgb * w.x + texture2D(rockTex, q2.xz).rgb * w.y + texture2D(rockTex, q2.xy).rgb * w.z;
    vec3 rock = mix(r, r2, 0.4);
    rock = mix(vec3(dot(rock, vec3(0.333))), rock, 0.3);
    return c * rock * 1.8;
  }
  // 11 CLAPBOARD: horizontal boards 0.15 m, each with its shadow line
  float board = fract(p.y / 0.15);
  return c * (0.93 + 0.07 * smoothstep(0.0, 0.25, board)) * mix(1.0, 0.95 + 0.1 * hash2(vec2(floor(p.y / 0.15), floor(p.x / 4.0))), nearFade(15.0, 40.0));
}
// a 4x4 ordered-dither threshold in [0, 1), for the NET's screen door
/*
 * MARINE (owner, 2026-11-27: boats "flat shaded and look distractingly cartoony"). On the boat material only (the marine
 * flag): paint a little faded and mottled, rust and water streaks down the sides, a ragged grime band at the waterline,
 * scuffed decks. vUV.y is the height above the boat's waterline (moored.ts marineFinish). Lighting in main(): a soft
 * wrapped sun instead of the cel step, a third of the rim, a gloss highlight, the sky in the paint at grazing angles, and
 * the river's light bounced up onto the low sides. Tunables: M_ below. NOTE no semicolons in comments here.
 */
#define M_SAT 0.6
#define M_WHITE 0.86
#define M_MOTTLE 0.07
#define M_STREAK 0.12
#define M_RUST vec3(0.78, 0.6, 0.46)
#define M_LINE 0.42
#define M_GRIME vec3(0.2, 0.22, 0.14)
#define M_SCUFF 0.12
#define M_WRAP 0.25
#define M_RIM 0.3
#define M_SPEC 0.32
#define M_SHINE 48.0
#define M_FRES 0.22
#define M_BOUNCE 0.18
vec3 marineLook(vec3 c, vec3 n, float h) {
  float lum = dot(c, vec3(0.3, 0.59, 0.11));
  c = mix(vec3(lum), c, M_SAT);
  c *= mix(1.0, M_WHITE, smoothstep(0.6, 0.92, lum));
  float near = nearFade(40.0, 140.0);
  float vert = step(abs(n.y), 0.7);
  vec2 p = faceCoords(n);
  c *= 1.0 + 2.0 * M_MOTTLE * (vnoise(p * vec2(0.3, 0.6) + n.xz * 5.0) - 0.5);
  float streak = smoothstep(0.6, 0.9, vnoise(vec2(p.x * 4.5, p.y * 0.18)) * (0.55 + 0.45 * vnoise(p * 0.4 + 3.7))) * vert * near;
  streak *= 0.4 + 0.6 * (1.0 - smoothstep(0.5, 3.5, h));
  c = mix(c, c * M_RUST, streak * 0.35) * (1.0 - M_STREAK * streak);
  float edge = M_LINE * (0.6 + 0.8 * vnoise(vec2(p.x * 1.3, 5.0)));
  float wl = (1.0 - smoothstep(edge * 0.55, edge, h)) * vert;
  c = mix(c, mix(c, M_GRIME, 0.55) * 0.75, wl);
  if (n.y > 0.7) c *= 1.0 + 2.0 * M_SCUFF * (vnoise(vWorld.xz * 1.4) - 0.5) * near;
  return c;
}
float bayer2(vec2 a) { a = floor(a); return fract(dot(a, vec2(0.5, a.y * 0.75))); }
float bayer4(vec2 a) { return bayer2(0.5 * a) * 0.25 + bayer2(a); }
// LACE, a NET quad whose uv.x is in [-2, -1]: Soler's stainless résille on the Ministère de la Culture (2004,
// landmarks/paris/audit/ministere-culture.ts). One quad is one panel, uv (-2..-1, v..v+1), floor(uv.y) its variant. A
// crackle of branching lines (the cell edges of a jittered grid, gapped in blotches so branches end) inside a panel frame;
// what is not steel is discarded. A line thinner than a pixel is widened to one and thinned by the dither instead, so the
// panel keeps its mean cover far off rather than sparkling.
#define LACE_PW 2.7
#define LACE_PH 3.6
#define LACE_CELL 0.62
#define LACE_LINE 0.1
#define LACE_FRAME 0.11
#define LACE_GAP 0.38
float laceKeep(vec2 uv) {
  vec2 m = vec2(uv.x + 2.0, fract(uv.y)) * vec2(LACE_PW, LACE_PH);
  float seed = floor(uv.y) * 7.31 + 1.7;
  vec2 q = m / LACE_CELL * vec2(1.0, 0.8);
  vec2 cell = floor(q);
  float best = 9.0, second = 9.0;
  for (float dx = -1.0; dx < 1.5; dx += 1.0) {
    for (float dz = -1.0; dz < 1.5; dz += 1.0) {
      vec2 o = cell + vec2(dx, dz);
      vec2 at = o + 0.1 + 0.8 * vec2(hash2(o + seed), hash2(o + seed + 17.0));
      float d = length(q - at);
      if (d < best) { second = best; best = d; } else if (d < second) { second = d; }
    }
  }
  float dl = 0.5 * (second - best) * LACE_CELL;
  float df = min(min(m.x, LACE_PW - m.x), min(m.y, LACE_PH - m.y));
  float px = 0.75 * max(fwidth(m.x), fwidth(m.y));
  float wl = 0.5 * LACE_LINE, wf = 0.5 * LACE_FRAME;
  float el = max(wl, px), ef = max(wf, px);
  float gap = step(LACE_GAP, vnoise(m * 0.9 + seed));
  return max(gap * step(dl, el) * wl / el, step(df, ef) * wf / ef);
}
void main(void) {
  vec3 n = normalize(vNormal);
  /*
   * 23 NET: an aviary's stainless mesh, drawn as a screen door (no blending, so no sorting): a share of its pixels
   * kept, the rest discarded so what is behind shows through. Face on the mesh is mostly holes; edge on, the wires
   * close up, so the share kept rises at grazing angles, as a real net greys over where you see it slantwise.
   */
  if (vSurface > 22.5 && vSurface < 23.5) {
    if (vUV.x < -0.5) {
      if (bayer4(gl_FragCoord.xy) >= laceKeep(vUV)) discard;
    } else {
      float edgeOn = 1.0 - abs(dot(n, vView));
      if (bayer4(gl_FragCoord.xy) > mix(0.3, 0.8, edgeOn * edgeOn)) discard;
    }
  }
  // a surface a builder asked for, in any static material; the automatic pale-stone look only on the monuments
  vec3 base = vSurface > 0.5 ? surfaceLook(vColour.rgb, n, vSurface) : marine > 0.5 ? marineLook(vColour.rgb, n, vUV.y) : stone > 0.5 ? dressed(vColour.rgb, n) : vColour.rgb;
  // a carved surface's own bent normal (the LOUVRE), for the smooth share of the sun and the sky only: the banded step stays
  // on the face's normal, or every carving near the band would speckle
  vec3 nb = normalize(n + gBump);
  float sunDot = dot(n, -normalize(sunDir));
  float sun = max(sunDot, 0.0);
  // banded rather than smooth: the step is what makes it read as drawn rather than rendered (not the boats: MARINE)
  bool hide = vSurface > 23.5 && vSurface < 24.5;
  sun = hide ? clamp((sunDot + H_WRAP) / (1.0 + H_WRAP), 0.0, 1.0) : marine > 0.5 ? clamp((sunDot + M_WRAP) / (1.0 + M_WRAP), 0.0, 1.0) : smoothstep(0.0, 0.02, sun - 0.5) * 0.55 + max(dot(nb, -normalize(sunDir)), 0.0) * 0.45;
  float up = nb.y * 0.5 + 0.5;
  vec3 lit = base * (mix(groundColour, skyColour, up) + sunColour * sun);
  // a rim light, so a dark shape never disappears into a dark background
  float rim = pow(1.0 - max(dot(n, -vView), 0.0), 3.0);
  // but mostly in the object's own brightness: added flat, it turned every thin dark thing (a bollard, a
  // lamp post, all glancing faces) pale sky-blue
  float lum = dot(vColour.rgb, vec3(0.3, 0.59, 0.11));
  lit += skyColour * rim * (0.18 + 0.47 * lum) * (hide ? H_RIM : marine > 0.5 ? M_RIM : 1.0);
  if (hide) {
    // wet coats shine, dry ones barely: the gloss falls off with the coat's brightness
    vec3 V = -normalize(vView);
    vec3 H = normalize(V - normalize(sunDir));
    lit += sunColour * pow(max(dot(n, H), 0.0), H_SHINE) * mix(H_SPEC_WET, H_SPEC_DRY, smoothstep(0.1, 0.45, lum)) * step(0.0, sunDot);
  }
  if (marine > 0.5) {
    vec3 V = -normalize(vView);
    vec3 H = normalize(V - normalize(sunDir));
    lit += sunColour * pow(max(dot(n, H), 0.0), M_SHINE) * M_SPEC * step(0.0, sunDot);
    if (vSurface < 0.5) lit = mix(lit, skyReflect(n), M_FRES * pow(1.0 - max(dot(n, V), 0.0), 4.0));
    lit += base * skyColour * M_BOUNCE * step(abs(n.y), 0.7) * (1.0 - smoothstep(0.0, 2.5, vUV.y));
  }
  /*
   * FLOODLIGHTS on the monuments after dark (night views 2026-10-05: City Hall, the Ferry Building and both bridges
   * were near-black shapes against the night sky — the real ones are floodlit). On the landmark and bridge materials
   * (the flood flag), a warm wash on the walls — vertical faces, brightest towards the eye so the lit side faces the rider —
   * scaled by the night. Roofs and the ground are left dark, as a floodlight leaves them.
   */
  if (flood > 0.5 && night > 0.0) {
    float wall = 1.0 - abs(n.y);
    float facing = 0.45 + 0.55 * max(dot(n, -vView), 0.0);
    lit += base * vec3(1.0, 0.86, 0.66) * (0.55 * wall * facing * night);
  }
  // a lamp head, a headlight, a traffic signal: bright by day, and the only thing lit after dark
  lit = mix(lit, vColour.rgb * (1.0 + 1.4 * night), vColour.a * (0.35 + 0.65 * night));
  // a lit window of the surface library, bright whatever the light outside
  if (gEmit > 0.0) {
    float k = hash2(floor(vUV + 0.001) + floor(n.xz * 7.0) * 13.0 + 5.0);
    vec3 room = k < 0.2 ? vec3(0.85, 0.92, 1.0) : mix(vec3(1.0, 0.78, 0.46), vec3(1.0, 0.9, 0.68), k);
    lit = mix(lit, room * 1.1, gEmit);
  }

  float fog = 1.0 - exp(-vDepth * fogDensity);
  gl_FragColor = vec4(mix(lit, fogColour, clamp(fog, 0.0, 1.0)), 1.0);
}
`

/** The same shading, for a mesh that is placed by its own world matrix rather than by instancing. */
const STATIC_VERTEX = `
precision highp float;
attribute vec3 position;
attribute vec3 normal;
attribute vec4 color;
attribute vec2 uv;
uniform mat4 world;
uniform mat4 viewProjection;
uniform mat4 vpRel;
uniform vec3 camPos;
uniform vec3 eye;
varying vec3 vNormal;
varying vec4 vColour;
varying float vDepth;
varying vec3 vView;
varying vec3 vWorld;
varying float vSurface;
varying vec2 vUV;
void main(void) {
  vec4 wp = world * vec4(position, 1.0);
  vUV = uv;
  vWorld = wp.xyz;
  // camera-relative (owner, 2026-12-04: z-fighting on every window at Versailles, 16 km out): see bindCameraRelative
  gl_Position = vpRel * vec4(wp.xyz - camPos, 1.0);
  vNormal = normalize(mat3(world) * normal);
  vColour = vec4(color.rgb, step(0.4, color.a) * (1.0 - step(0.9, color.a)));
  vView = normalize(wp.xyz - eye);
  vDepth = gl_Position.w;
  // a surface from the landmark library (SURFACES below), carried as a small alpha: id / 64, ids up to 24 (0.39
  // stays clear of the 0.4 that marks a light, models.ts EMIT)
  vSurface = color.a < 0.39 ? floor(color.a * 64.0 + 0.5) : 0.0;
}
`

let registered = false

/**
 * The landmark surface library: what a face of a modelled building is made of, drawn procedurally by the
 * landmark material (in world metres, so every building shares the same brick and stone). A builder passes
 * `surfaceTag(SURFACES.brick)` as the quad's tag. Tag 0 is the old default, pale dressed stone by colour.
 */
export const SURFACES = { ashlar: 1, brick: 2, granite: 3, terracotta: 4, concrete: 5, glass: 6, metal: 7, stucco: 8, copper: 9, tile: 10, clapboard: 11, rock: 12, foliage: 13, planks: 14, panel: 15, clipped: 16, blossom: 17, mirror: 18, moucharabieh: 19, tessera: 20, locks: 21, setts: 22, net: 23, hide: 24 } as const
export type Surface = keyof typeof SURFACES
export const surfaceTag = (s: Surface): number => SURFACES[s] / 64

/**
 * `instanced: false` gives the variant for a mesh drawn once, in place — street furniture baked into a tile,
 * for example. Everything else is thin-instanced.
 */
export function cartoonMaterial(scene: Scene, name = 'cartoon', instanced = true): ShaderMaterial {
  const existing = scene.materials.find((m) => m.name === name)
  if (existing) return existing as ShaderMaterial
  if (!registered) {
    Effect.ShadersStore['cartoonVertexShader'] = VERTEX
    Effect.ShadersStore['cartoonFragmentShader'] = FRAGMENT
    Effect.ShadersStore['cartoonStaticVertexShader'] = STATIC_VERTEX
    Effect.ShadersStore['cartoonStaticFragmentShader'] = FRAGMENT
    registered = true
  }
  const mat = new ShaderMaterial(name, scene, instanced ? 'cartoon' : 'cartoonStatic', {
    attributes: instanced
      ? ['position', 'normal', 'color', 'world0', 'world1', 'world2', 'world3', 'instColor']
      : ['position', 'normal', 'color', 'uv'],
    uniforms: ['world', 'viewProjection', 'vpRel', 'camPos', 'eye', 'sunDir', 'sunColour', 'skyColour', 'groundColour',
      'fogColour', 'fogDensity', 'night', 'stone', 'flood', 'marine'],
    samplers: ['rockTex'],
    defines: [`#define FACADE_DETAIL ${FACADE_DETAIL}`],
  })
  // the photographed rock for the `rock` surface (Poly Haven via Trail Trainer: public/rocks/textures)
  const rockTex = new Texture(typeof document === 'undefined' ? 'rocks/textures/rock_grey_diff.jpg' : new URL('rocks/textures/rock_grey_diff.jpg', document.baseURI).href, scene)
  rockTex.wrapU = rockTex.wrapV = Texture.WRAP_ADDRESSMODE
  mat.setTexture('rockTex', rockTex)
  applyCartoonLook(mat, DAYLIGHT)
  // the monuments' pale surfaces as dressed stone (BUGS.md #8); everything else stays flat
  mat.setFloat('stone', name === 'cartoonLandmark' || name === 'cartoonBridge' ? 1 : 0)
  // floodlit after dark: the monuments, the bridge structures, and the skyline's far landmarks and bridges
  mat.setFloat('flood', name === 'cartoonLandmark' || name === 'cartoonBridge' || name.startsWith('cartoonSkyline') ? 1 : 0)
  // the boats' own look (MARINE in the fragment shader)
  mat.setFloat('marine', name === 'cartoonBoat' ? 1 : 0)
  mat.backFaceCulling = true
  /**
   * An explicit depth function, so nothing inherits one.
   *
   * The ground layers deliberately draw with ALWAYS — within a painted layer the last quad wins — and
   * Babylon only sets `depthFunction` for materials that specify one, leaving the previous material's state
   * bound for every material that does not. Whatever happened to be drawn after a road then had no depth
   * test either, which is invisible until something new joins the scene and changes the order things are
   * drawn in, and then the whole city goes wrong at once.
   */
  mat.depthFunction = Constants.LEQUAL
  bindCameraRelative(mat, scene)
  return mat
}

export function applyCartoonLook(mat: ShaderMaterial, look: SkyLook): void {
  mat.setVector3('sunDir', look.sun)
  mat.setColor3('sunColour', look.sunColour)
  mat.setColor3('skyColour', look.skyColour)
  mat.setColor3('groundColour', look.groundColour)
  mat.setColor3('fogColour', look.fogColour)
  mat.setFloat('fogDensity', look.fogDensity)
  mat.setFloat('night', NIGHT)
}

export function updateCartoonEye(scene: Scene, eye: Vector3): void {
  for (const m of scene.materials) {
    if (m.name.startsWith('cartoon')) (m as ShaderMaterial).setVector3('eye', eye)
  }
}

