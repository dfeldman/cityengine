/**
 * The material every building is drawn with, and the reason the facade generator works at all.
 *
 * Two pages are bound at once because they are sampled differently and cannot share a texture:
 *
 *   `wall`   a seamless material page for this style, sampled with REPEATING uvs in metres, so a twelve-metre
 *            wall gets five courses of brick rather than one brick stretched twelve metres.
 *   `atlas`  the painted elements, sampled with CLAMPED uvs inside one cell, so a window stays in its cell.
 *
 * A per-vertex `kind` attribute picks between them, which keeps a whole style down to one draw call.
 *
 * Then the tint. Both pages store **alpha as a mask, not as transparency**:
 *
 *     colour = albedo.rgb * mix(vec3(1.0), tint, albedo.a)
 *
 * The brick page is painted pale, so `tint` makes it red on one street and yellow-buff on the next; the
 * mortar is painted with a low mask and stays pale in both; glass is painted with a zero mask and keeps the
 * colour it was given, because a red building does not have red windows. That one line is what lets seven
 * styles and four palettes each cover a city without a single repeated-looking building.
 *
 * Lighting is deliberately simple — a sun term and a sky/ground hemisphere — because the facades carry their
 * own painted shading (the reveal shadow in every opening is doing the work a real light could not do at this
 * cost), and because the platform runs on whatever GPU the rider's machine has.
 */
import { Color3 } from '@babylonjs/core/Maths/math.color'
import { anisotropic } from './aniso.ts'
import { facadeTexUrl } from './facade-ktx2.ts'
import type { Engine } from '@babylonjs/core/Engines/engine'
import { Vector3, Vector4 } from '@babylonjs/core/Maths/math.vector'
import { Constants } from '@babylonjs/core/Engines/constants'
import { Effect } from '@babylonjs/core/Materials/effect'
import { bindCameraRelative } from './camera-relative.ts'
import { ShaderMaterial } from '@babylonjs/core/Materials/shaderMaterial'
import { Texture } from '@babylonjs/core/Materials/Textures/texture'
import { RawTexture2DArray } from '@babylonjs/core/Materials/Textures/rawTexture2DArray'
import type { Scene } from '@babylonjs/core/scene'
import { STYLES, wallPageOf } from '../city/facade.ts'
import { GRASS_GLSL, GRASS_CODE_BASE, GRASS_CODE_STEP, GRASS_UNIFORMS, bindGrass, getGrassDetail } from './grass-glsl.ts'
import { PLAZA_GLSL, PLAZA_CODE_BASE, PLAZA_CODE_STEP } from './plaza-glsl.ts'
import { LITTER_GLSL, LITTER_UNIFORMS, SITE, bindLitter, litterDefines, litterSamplers } from './litter-glsl.ts'
import { SHOP_IM_GLSL, bindShopInteriors } from './shop-interiors.ts'

const VERTEX = `
precision highp float;
attribute vec3 position;
attribute vec3 normal;
attribute vec2 uv;
attribute vec4 color;      // rgb = the building's palette tint, a = which page to sample
attribute vec2 uv2;        // weathering: the building's foot height (mesh frame) and its seed, 0 seed = none (buildings.ts)
uniform mat4 worldViewProjection;
uniform mat4 world;
uniform mat4 vpRel;
uniform vec3 camPos;
varying vec2 vUV;
varying vec3 vNormal;
varying vec3 vTint;
varying float vKind;
varying float vDepth;
varying vec3 vWorld;
varying vec2 vFoot;        // height above the building's foot, its seed
// how deep the building runs behind this wall, + 1 in metres, packed as uv2.y's integer part (0 = not known): shop rooms skip shallow ones
varying float vRoomD;
#if PAGE_ARRAY > 0
// (2026-12-09) a page set's glass looks, by layer: the layer rides in color.a, PAGE_STRIDE a step (facadePagesMaterial)
uniform vec4 glassMixes[PAGE_LAYERS];
varying vec4 vGlassMix;
#endif


void main(void) {
  vec4 wp = world * vec4(position, 1.0);
  float dq = floor(uv2.y);
  vFoot = vec2(position.y - uv2.x, uv2.y - dq);
  vRoomD = dq;
  // camera-relative: render/camera-relative.ts (windows fought their walls 16 km out, on the road to Versailles)
  gl_Position = vpRel * vec4(wp.xyz - camPos, 1.0);
  vUV = uv;
  vNormal = normalize(mat3(world) * normal);
  vTint = color.rgb;
  vKind = color.a;
  vWorld = wp.xyz;
  vDepth = gl_Position.w;
#if PAGE_ARRAY > 0
  vGlassMix = glassMixes[int(clamp(floor((color.a + 0.0001) / PAGE_STRIDE), 0.0, float(PAGE_LAYERS - 1)))];
#endif
}
`

const FRAGMENT = `
#extension GL_OES_standard_derivatives : enable
precision highp float;
varying vec2 vUV;
varying vec3 vNormal;
varying vec3 vTint;
varying float vKind;
varying float vDepth;
varying vec3 vWorld;
uniform sampler2D wallTex;
uniform sampler2D atlasTex;
uniform vec3 sunDir;
uniform vec3 sunColour;
uniform vec3 skyColour;
uniform vec3 groundColour;
uniform vec3 fogColour;
uniform float fogDensity;
uniform vec3 eye;
uniform vec3 zenith;
uniform vec3 horizon;
uniform float night;
uniform float flatGround;  // 1 for the ground variant: parks and pavements, drawn without culling
uniform float weathering;  // 0..1, Menu → Settings → Graphics → Weathering
uniform float stoneKind;   // what the style's wall is, for FACADE_DETAIL: 0 other, 1 dressed stone, 2 render (STONE_PAGES)
uniform float pageCourses; // stone courses in one wall page, 0 = none painted
#if PAGE_ARRAY > 0
precision highp sampler2DArray;
uniform sampler2DArray pageTex;  // (2026-12-09) every page of a set, a layer each (facadePagesMaterial)
varying vec4 vGlassMix;
#else
uniform vec4 glassMix;     // per style (GLASS_LOOKS): odds a pane has sheers, drapes drawn back, a blind, and how bright an empty room reads
#endif
uniform float glassCoat;   // per style: odds a building with no glass tint of its own gets coated (tinted, reflective) glass
varying vec2 vFoot;
varying float vRoomD;

/*
 * WEATHERING (owner, 2026-11-18: "better materials… building weathering"). A painted page tiles the same at the
 * pavement as under the cornice, and a whole wall comes out one even fill. Real walls are dirtiest where the street
 * splashes them, streaked where rain runs off, patchy where they were repaired, and no two buildings are quite the
 * same colour. Each a strength; all scaled by \`weathering\`.
 */
#define W_GRIME_H 1.15     // metres of street grime at a wall's foot (ragged: 0.75..1.25 of this)
#define W_GRIME_DARK 0.24  // how much darker at the very foot
#define W_GRIME_DESAT 0.35 // and how much greyer
#define W_STREAK 0.11      // run-off streaks down the wall
#define W_PATCH 0.07       // low-frequency patchiness (repairs, damp, sun-bleaching)
#define W_TONE 0.075       // each building's own brightness, ±
#define W_WARM 0.035       // and its own warmth, ±
#define W_BOUNCE 0.20      // sunlight the street throws back up on the lowest storeys
#define W_BOUNCE_H 4.0     // metres it fades over

float wHash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float wNoise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(wHash(i), wHash(i + vec2(1.0, 0.0)), f.x), mix(wHash(i + vec2(0.0, 1.0)), wHash(i + vec2(1.0, 1.0)), f.x), f.y);
}

/*
 * STONE DETAIL (owner, 2026-11-26: the Haussmann fronts are good but "a little bit too perfect"). Every block of a
 * painted page is the same stone, and every front the same clean cream. Real Paris limestone is bedded (long soft
 * blotches, warmer and cooler), each course came from a different block, an uncleaned front carries a grey-black
 * crust, and the joints are recessed so the sun picks out each course. Menu → Settings → Graphics → Detailed facades:
 * FACADE_DETAIL 1 is arithmetic only (phones, on Auto), 2 adds the crust, render grain and a relief probe (2 fetches).
 */
#ifndef FACADE_DETAIL
#define FACADE_DETAIL 0
#endif
#ifndef GRASS_DETAIL
#define GRASS_DETAIL 0
#endif
#ifndef GRASS_AREAS
#define GRASS_AREAS 0
#endif
#if GRASS_AREAS > 0
${GRASS_GLSL}
#endif
#ifndef PLAZA_AREAS
#define PLAZA_AREAS 0
#endif
#if PLAZA_AREAS > 0
${PLAZA_GLSL}
#endif
${LITTER_GLSL}
#define F_MOTTLE 0.065     // bedding in the stone, ± brightness (half this on styles that are neither stone nor render)
#define F_HUE 0.03         // and its warm/cool drift, ±
#define F_COURSE 0.045     // each painted course of the page its own stone, ±
#define F_BLOCK 0.03       // and block-sized variation along the course, ±
#define F_SOOT 0.14        // the black crust on an uncleaned front: this much darker
#define F_SOOT_DESAT 0.3   // and this much greyer
#define F_SOOT_COVER 0.62  // noise level the crust starts at (higher = less of it)
#define F_SOOT_ODDS 0.45   // the share of stone buildings never cleaned
#define F_GRAIN 0.05       // render's trowel grain, ±
#define F_RELIEF 1.3       // relief: shade per unit of luminance step up the wall
#define F_RELIEF_M 0.025   // metres up the wall the relief probe looks
#define F_RELIEF_MAX 0.2
#define W_RECESS_STONE 0.20   // window depth, metres: dressed stone (Haussmann), render (SF stucco, sash), anything else
#define W_RECESS_RENDER 0.10
#define W_RECESS_OTHER 0.10
#define W_REVEAL_SHADE 0.62   // the exposed side of the opening, against the lit wall
#define F_NEAR 40.0        // the fine terms (courses, grain, relief) are gone by here, metres
float fHash(vec2 p) {
  vec3 p3 = fract(vec3(p.xyx) * 0.1031);
  p3 += dot(p3, p3.yzx + 33.33);
  return fract((p3.x + p3.y) * p3.z);
}
float fNoise(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(fHash(i), fHash(i + vec2(1.0, 0.0)), f.x), mix(fHash(i + vec2(0.0, 1.0)), fHash(i + vec2(1.0, 1.0)), f.x), f.y);
}

// The sky, as a function of direction. There is no environment map — a city of this size cannot afford one
// per material and would not gain much — so the sky is the same two-colour gradient the ambient term uses,
// which means a reflection always agrees with the light in the scene.
#define SK_FREQ 5.0        // far-skyline noise: masses around the compass
#define SK_H0 0.05         // silhouette height (tan of elevation): base, and the noise's range on top of it
#define SK_H1 0.17
#define SK_DARK 0.62       // masses are this much of the horizon haze
#define SK_COVER 0.85
#define SK_WIN_X 90.0      // night window grid: columns per radian, rows per unit of elevation
#define SK_WIN_Y 70.0
vec3 skyAt(vec3 dir) {
  float up = clamp(dir.y, -1.0, 1.0);
  vec3 above = mix(horizon, zenith, pow(max(up, 0.0), 0.55));
  // below the horizon a window reflects the street, not the sky, which is what stops ground-floor glass from
  // glowing brighter than the sky above it
  vec3 below = mix(horizon * 0.55, groundColour * 1.4, pow(max(-up, 0.0), 0.6));
#if FACADE_DETAIL > 0
  // the far city: a noise silhouette of building masses along the horizon, darker than the haze it stands in, lit rows at night
  // (glass only reaches here; tunables SK_*)
  vec2 sp = normalize(dir.xz + vec2(1e-4)) * SK_FREQ;
  float sh = SK_H0 + SK_H1 * (fNoise(sp) * 0.65 + fNoise(sp * 3.1) * 0.35);
  float inCity = (1.0 - smoothstep(sh - 0.012, sh, up)) * smoothstep(-0.03, 0.0, up);
  vec3 mass = horizon * SK_DARK;
  vec2 wc2 = floor(vec2(atan(dir.z, dir.x) * SK_WIN_X, up * SK_WIN_Y));
  mass += vec3(1.0, 0.8, 0.5) * step(0.7, fHash(wc2)) * night * 0.9 * step(0.0, up);
  above = mix(above, mass, inCity * SK_COVER);
#endif
  return up > 0.0 ? above : below;
}

/*
 * Is the eye looking at this surface from underneath? The TRUE slope, from screen-space derivatives — not
 * the vertex normal, which on draped ground is always straight up. Testing "is the eye below this point"
 * made every hillside that rose above the eye transparent. The derivative normal is flipped to face the
 * eye, and if that eye-facing normal points down, the eye is under the ground.
 */
bool underside(vec3 p, vec3 e) {
  vec3 n = cross(dFdx(p), dFdy(p));
  float len = length(n);
  if (len < 1e-10) return false;
  n /= len;
  if (dot(n, e - p) < 0.0) n = -n;
  return n.y < -0.05;
}

// glass tint strength (Dress.glassTint): the interior's gain, and how far the reflection leans to the tint
#define GLASS_BODY 2.2
#define GLASS_SKY_GAIN 1.5
#define GLASS_SKY_MIX 0.45
// a PALE tint (luminance from LO to 0.9) also lifts the room's gain by up to GLASS_PALE_GAIN: silver and pale-blue glass (La Defense)
// would otherwise read as dark as the painted pane. Dark tints (lum < LO) are untouched.
#define GLASS_PALE_GAIN 0.32
#define GLASS_PALE_LO 0.55

/*
 * WINDOW DRESSING and COATED GLASS (FACADE_DETAIL > 0; owner, 2026-11-26: "everything is a dark glass").
 *
 * A pane is only dark when the room behind it is. Paris's French windows mostly hang white voile behind clear
 * glass, so a Haussmann front reads as pale panes in white frames; SF sash windows have blinds and lace; offices
 * have blinds pulled to all heights. That is a BACKING behind the glass, lit by the daylight coming in through it,
 * not a tint — a tint multiplies, and white multiplies to nothing. Each pane picks one by its own random (winR).
 *
 * Towers with no glass tint of their own pick a COATING by building seed, from the glass the trade actually sells:
 * metal oxides in the melt give green (iron), grey (cobalt) and bronze (selenium); a reflective coating gives
 * silver or blue mirror; contemporary low-e is near-clear with a faint blue-green cast. Coated glass also reflects
 * more square-on (G_F0_*), which is why a tower reads as its colour and the sky even head-on.
 */
#define G_SHEER vec3(0.93, 0.91, 0.86)  // voile: a warm white
#define G_SHEER_COVER 0.8   // how much of the room a sheer hides
#define G_SUN_IN 0.55       // how much of the sun on the facade reaches a curtain behind the glass
#define G_BEHIND 0.8        // the daylight behind the glass, against the wall's
#define G_DRAPE_W 0.22      // a drawn-back curtain's width, of the pane (0.6..1.4 of this)
#define G_BLIND vec3(0.86, 0.84, 0.79)
#define G_FOLDS 7.0         // folds across a sheer (FACADE_DETAIL 2), and how deep
#define G_FOLD_AMP 0.1
#define G_SHOP_H 2.6        // no dressing on a pane whose centre is below this, metres: shop windows
// A SHOP WINDOW (an atlas pane centred below G_SHOP_H) is a lit shop, not a dark room under a sky mirror: the street-level eye sees it at
// a grazing angle, so plain glass reflected the horizon / below-horizon haze and every ground floor read as a flat navy sheet.
#define SHOP_LIGHT vec3(1.0, 0.86, 0.68)  // the shop's own lamps, warm; times SHOP_LIGHT_AMT, plus the daylight behind the glass
#define SHOP_LIGHT_AMT 0.55
#define SHOP_GOODS 0.4      // goods on display: a band of colour low in the window, per shop
#define SHOP_GOODS_TOP 0.4  // the display's top, of the pane's height
#define SHOP_REFL vec3(0.44, 0.40, 0.35)  // what a shop window reflects: the pavement and the houses across the street (albedo)
#define SHOP_FRESNEL_MAX 0.42
#define SHOP_CELL_H 3.35   // metres: an atlas cell this tall is a ground storey (upper storeys' cells are 2.8..3.4)
#define SHOP_SLOPE_H 2.4   // …and is a shop if its centre is within G_SHOP_H + this of the building's foot
#define G_F0 0.05           // reflectance square-on: clear glass, tinted, blue reflective, silver mirror
#define G_F0_COAT 0.14
#define G_F0_BLUE 0.20
#define G_TINT_SAT 0.62     // how much of a glass tint's chroma survives (1 = as the hex says)
#define G_JITTER 0.07       // per-pane normal jitter, curtain-wall tiles; and the (smaller) atlas windows'
#define G_JITTER_ATLAS 0.035
#define G_F0_MIRROR 0.38
#define G_ATLAS vec2(8.0, 21.0)  // atlas cells across and down (tools/facadegen/paint.py COLS, ROWS)
#define G_ART 0.9375        // a cell's painted part, ART / CELL (240 / 256)

vec3 coatColour(float k) {
  return k < 1.0 ? vec3(0.45, 0.58, 0.57)   // blue-green low-e, the commonest tower glass since the 1990s
       : k < 2.0 ? vec3(0.42, 0.52, 0.64)   // blue reflective
       : k < 3.0 ? vec3(0.60, 0.48, 0.36)   // bronze
       : k < 4.0 ? vec3(0.46, 0.48, 0.52)   // grey
       : k < 5.0 ? vec3(0.80, 0.84, 0.88)   // silver mirror
       : vec3(0.72, 0.82, 0.80);            // contemporary near-clear
}

/*
 * ROOFS (docs/VISUAL-UPGRADE-PLAN.md item 5; FACADE_DETAIL > 0). A roof triangle carries kind 3..6 (roofs.ts) and is drawn here by
 * material from the building's roof colour, in metres on the slope: seams, courses and tiles fade by ROOF_FINE_NEAR..FAR so a far
 * roof is its mean colour, not moire. All arithmetic.
 */
#define ROOF_FINE_NEAR 22.0   // metres: the seams / courses / tiles are full strength inside this, gone by FAR
#define ROOF_FINE_FAR 100.0
#define ROOF_SLOPE_STRETCH 1.35 // slope length per metre of plan, on a pitched face (its normal is not the true slope normal)
#define ROOF_ZINC vec3(0.60, 0.64, 0.69)  // zinc's blue-grey, scaled by the palette roof's luminance (was 0.46,0.50,0.55: navy from above, IGN 2026-12-12)
#define ROOF_ZINC_SEAM 0.5    // standing-seam pitch, metres
#define ROOF_ZINC_SEAM_DARK 0.17
#define ROOF_PATINA 0.12      // broad lighter/greener drifts on zinc
#define ROOF_SHEEN_POW 26.0   // zinc's sun glint; its strength is roofSheen below
#define ROOF_ZINC_SHEEN 0.16
#define ROOF_SLATE vec3(0.38, 0.41, 0.47)  // lighter, still blue (was 0.27,0.29,0.33)
#define ROOF_SLATE_H 0.24     // slate course height and width, metres
#define ROOF_SLATE_W 0.32
#define ROOF_TILE vec3(0.68, 0.36, 0.25)  // clay tile: orange-red, pulled toward the palette's roof by ROOF_TILE_KEEP
#define ROOF_TILE_KEEP 0.3
#define ROOF_TILE_W 0.26      // a barrel's width across the slope, and a tile's length down it
#define ROOF_TILE_L 0.38
#define ROOF_TILE_VAR 0.2     // per-tile brightness, +-
#define ROOF_TAR vec3(0.56, 0.565, 0.58)  // a cool grey: the warm sun turned warm-grey tar cream from above (IGN 2026-12-12)   // flat roofs: warm-grey tar and gravel, with lighter membrane patches…
#define ROOF_COAT vec3(0.70, 0.72, 0.76)  // …a white / silver reflective coating on ROOF_COAT_ODDS of them
#define ROOF_TAN vec3(0.62, 0.59, 0.53)   // …and a tan granule cap sheet on ROOF_TAN_ODDS
#define ROOF_COAT_ODDS 0.22
#define ROOF_TAN_ODDS 0.08
#define ROOF_FLAT_KEEP 0.12   // how much of the palette's (dark grey) roof colour survives on a flat roof
#define ROOF_PATCH_AMT 0.32   // a membrane patch's strength
#define ROOF_GRAIN 0.07       // the gravel's fine speckle, +- (fades with distance)
#define ROOF_PATCH_ODDS 0.78  // noise level above which a membrane patch shows (higher = fewer)
#define ROOF_GUTTER 0.05      // the eave's dark band: this fraction of a pitched face's uv.v (0 at the eave)
#define ROOF_GUTTER_DARK 0.45
vec3 roofSurface(float k, vec3 tint, vec3 pos, vec3 n, float depth, float uvv, float seed, out float sheen) {
  sheen = 0.0;
  float L = dot(tint, vec3(0.299, 0.587, 0.114));
  float fine = 1.0 - smoothstep(ROOF_FINE_NEAR, ROOF_FINE_FAR, depth);
  float tone = 1.0 + (fract(seed * 5.17) - 0.5) * 0.24;   // each roof its own age
  vec2 dn = n.xz;
  float dl = length(dn);
  bool pitched = dl > 0.12 && n.y < 0.8;
  vec2 dd = pitched ? dn / dl : vec2(1.0, 0.0);   // down the slope
  vec2 tg = vec2(-dd.y, dd.x);
  vec2 q = vec2(dot(pos.xz, tg), dot(pos.xz, dd) * (pitched ? ROOF_SLOPE_STRETCH : 1.0));
  vec3 c;
  if (k < 3.5) {
    // zinc: standing seams down the slope, each sheet a touch different, a sheen, patina drifts
    float sx = q.x / ROOF_ZINC_SEAM;
    float sid = floor(sx);
    float fr = fract(sx);
    float sd = min(fr, 1.0 - fr) * ROOF_ZINC_SEAM;
    c = ROOF_ZINC * (0.48 + 0.6 * L) * tone;
    c *= 1.0 + (fHash(vec2(sid, seed * 37.0)) - 0.5) * 0.09 * fine;
    float pat = fNoise(pos.xz / 5.0 + seed * 11.0) * 0.6 + fNoise(pos.xz / 1.3 + seed * 3.0) * 0.4 - 0.5;
    c = mix(c, vec3(dot(c, vec3(0.333))) * vec3(0.95, 1.03, 0.98), clamp(pat * 2.0, 0.0, 1.0) * ROOF_PATINA * 3.0) * (1.0 + pat * ROOF_PATINA);
    float seam = 1.0 - smoothstep(0.012, 0.034, sd);
    c *= 1.0 - ROOF_ZINC_SEAM_DARK * seam * fine;
    c += 0.05 * smoothstep(0.034, 0.07, sd) * (1.0 - smoothstep(0.07, 0.12, sd)) * fine;  // the seam's lit shoulder
    float cj = 1.0 - smoothstep(0.01, 0.025, abs(fract(q.y / 2.2 + fHash(vec2(sid, 1.0))) - 0.5) * 2.2 - 1.05);
    c *= 1.0 - 0.07 * cj * fine;
    sheen = ROOF_ZINC_SHEEN * (pitched ? 1.0 : 0.5);
  } else if (k < 4.5) {
    // slate: offset courses, each slate its own grey
    float row = floor(q.y / ROOF_SLATE_H);
    float cx = q.x / ROOF_SLATE_W + 0.5 * mod(row, 2.0);
    vec2 id = vec2(floor(cx), row);
    vec2 f = vec2(fract(cx), fract(q.y / ROOF_SLATE_H));
    c = ROOF_SLATE * (0.7 + 0.8 * L) * tone;
    c *= 1.0 + (fHash(id + seed * 50.0) - 0.5) * 0.3 * (0.4 + 0.6 * fine);
    c = mix(c, c * vec3(1.15, 1.05, 0.9), step(0.93, fHash(id + 7.0)) * fine);
    float gap = max(1.0 - smoothstep(0.0, 0.05, f.x), 1.0 - smoothstep(0.0, 0.1, f.y)) * fine;
    c *= 1.0 - 0.32 * gap;
    sheen = 0.04;
  } else if (k < 5.5) {
    // clay tile: barrel rows, a shade across each barrel, a shadow line under each course, every tile its own red
    float row = floor(q.y / ROOF_TILE_L);
    float cx = q.x / ROOF_TILE_W + 0.5 * mod(row, 2.0);
    vec2 id = vec2(floor(cx), row);
    vec2 f = vec2(fract(cx), fract(q.y / ROOF_TILE_L));
    c = mix(ROOF_TILE, tint * 1.15, ROOF_TILE_KEEP) * tone;
    float tv = fHash(id + seed * 50.0) - 0.5;
    c *= 1.0 + tv * 2.0 * ROOF_TILE_VAR * (0.35 + 0.65 * fine);
    c *= 1.0 + vec3(0.12, 0.0, -0.12) * (fHash(id + 3.0) - 0.5) * 2.0;
    c *= 1.0 + (0.5 - 0.5 * cos(f.x * 6.2832) - 0.5) * 0.28 * fine;
    c *= 1.0 - 0.34 * (1.0 - smoothstep(0.0, 0.14, 1.0 - f.y)) * fine;
    sheen = 0.03;
  } else {
    // flat: tar and gravel, with lighter membrane patches and the odd plant-room block
    vec2 g = pos.xz;
    float rk = fract(seed * 13.71);   // which finish this roof has
    vec3 fin = rk < ROOF_COAT_ODDS ? ROOF_COAT : rk < ROOF_COAT_ODDS + ROOF_TAN_ODDS ? ROOF_TAN : ROOF_TAR;
    c = mix(fin, tint, ROOF_FLAT_KEEP) * tone;
    c *= 1.0 + (fNoise(g * 7.0 + seed * 9.0) - 0.5) * 2.0 * ROOF_GRAIN * fine + (fNoise(g / 3.0 + seed * 13.0) - 0.5) * 0.08;
    vec2 cell = floor(g / vec2(3.4, 2.5) + seed * 29.0);
    float pr = fHash(cell);
    c = mix(c, c * vec3(1.12, 1.11, 1.10) + 0.04, step(ROOF_PATCH_ODDS, pr) * ROOF_PATCH_AMT * (0.4 + 0.6 * fine));
    vec2 bc = floor(g / 7.0 + seed * 41.0);
    vec2 bf = fract(g / 7.0 + seed * 41.0);
    float blk = step(0.84, fHash(bc + 5.0)) * step(0.2, bf.x) * step(bf.x, 0.55) * step(0.25, bf.y) * step(bf.y, 0.6);
    c = mix(c, vec3(0.62, 0.63, 0.64), blk * 0.8);
  }
  if (pitched) c *= 1.0 - ROOF_GUTTER_DARK * (1.0 - smoothstep(0.0, ROOF_GUTTER, uvv)) * (0.3 + 0.7 * fine);
  return c;
}

/*
 * INTERIOR MAPPING (FACADE_DETAIL 2; docs/VISUAL-UPGRADE-PLAN.md item 3.3). Behind a tinted or coated pane there is a room: a ray from the eye,
 * through the point on the pane, into a box (ceiling, back wall, side walls, floor), shaded by the cell's own random. Arithmetic only.
 */
#define IM_W 3.0          // room width (the pane's), height and base depth, metres; depth varies by IM_DEPTH_VAR per room
#define IM_H 3.2
#define IM_D 4.0
#define IM_DEPTH_VAR 3.0
#define IM_AMT 0.9        // how much of the pane's dark fill the room replaces
#define IM_LIGHT_DAY 0.35 // ceiling lights, day (some rooms keep them on)
vec3 roomMap(vec3 view, vec3 n, vec3 uAxis, vec2 pf, float r) {
  vec3 t = normalize(vec3(uAxis.x, 0.0, uAxis.z) + vec3(1e-5, 0.0, 0.0));
  vec3 nh = normalize(vec3(n.x, 0.0, n.z) + vec3(1e-5, 0.0, 0.0));
  vec3 v = vec3(dot(view, t), view.y, dot(view, -nh));   // into the room is +z
  v.z = max(v.z, 0.05);
  float D = IM_D + IM_DEPTH_VAR * fract(r * 3.7);
  vec3 o = vec3((pf.x - 0.5) * IM_W, (pf.y - 0.5) * IM_H, 0.0);
  float sz = D / v.z;
  float sx = v.x > 0.0 ? (IM_W * 0.5 - o.x) / v.x : v.x < 0.0 ? (-IM_W * 0.5 - o.x) / v.x : 1e9;
  float sy = v.y > 0.0 ? (IM_H * 0.5 - o.y) / v.y : v.y < 0.0 ? (-IM_H * 0.5 - o.y) / v.y : 1e9;
  float s = min(sz, min(sx, sy));
  vec3 h = o + v * s;
  float hue = fract(r * 5.31);
  vec3 wallC = mix(vec3(0.80, 0.78, 0.72), mix(vec3(0.62, 0.70, 0.74), vec3(0.78, 0.66, 0.55), hue), 0.6 + 0.4 * fract(r * 9.1));
  vec3 c;
  if (s == sy && v.y > 0.0) {
    // ceiling, with a light panel
    c = vec3(0.86);
    float lp = (1.0 - smoothstep(0.28, 0.4, abs(h.x - 0.0))) * (1.0 - smoothstep(0.3, 0.45, abs(h.z - D * 0.5) / D * 2.0 * 0.5));
    c = mix(c, vec3(1.0, 0.95, 0.85) * 1.6, lp * (night > 0.01 ? 1.0 : IM_LIGHT_DAY * step(0.6, fract(r * 13.7))));
  } else if (s == sy) {
    c = vec3(0.30, 0.28, 0.27) * (0.8 + 0.4 * fNoise(h.xz * 2.0 + r * 9.0));  // floor: carpet
  } else if (s == sx) {
    c = wallC * 0.78;
  } else {
    c = wallC * (0.95 - 0.35 * smoothstep(0.0, D, D - h.z * 0.0) * 0.0);
    // a desk and a partition now and then
    float desk = step(0.55, fract(r * 17.3)) * step(abs(h.y + IM_H * 0.5 - 0.75), 0.04 + 0.35 * step(h.y, -IM_H * 0.5 + 1.1));
    c = mix(c, c * 0.5, desk * 0.5);
  }
  c *= 1.0 / (1.0 + 0.1 * s);   // light falls off down the room
  return c;
}
#if SHOP_IM > 0
precision highp sampler2DArray;
${SHOP_IM_GLSL}
#endif

void main(void) {
  // The ground variant is drawn with culling off, so it must refuse its own underside, or a lawn standing
  // above the eye becomes a green ceiling.
  if (flatGround > 0.5 && underside(vWorld, eye)) discard;
  // vKind: 0 = the seamless wall page (uv in metres, wrapped), 1 = the element atlas (uv already a cell)
#if PAGE_ARRAY > 0
  // a page set: the alpha is layer * PAGE_STRIDE + kind, and every kind samples the page (massing: walls 0, roofs 3..6)
  float pageL = floor((vKind + 0.0001) / PAGE_STRIDE);
  float kindV = vKind - pageL * PAGE_STRIDE;
  vec4 w = texture(pageTex, vec3(vUV, pageL));
  vec4 a = w;
  vec4 glassMix = vGlassMix;
#else
  float kindV = vKind;
  vec4 w = texture2D(wallTex, vUV);
  vec4 a = texture2D(atlasTex, vUV);
#endif
  // the kind is the alpha's integer part; its fraction carries a glass tint (buildings.ts glassCode, GLASS_SCALE 8192)
  float kindRaw = floor(kindV + 0.0001);
  // 3..6 = a ROOF surface drawn procedurally (roofs.ts ROOF_KIND_*): zinc, slate, tile, flat. It samples the wall page like kind 0.
  float roofK = kindRaw > 2.5 ? kindRaw - 2.0 : 0.0;
  float kindInt = kindRaw > 2.5 ? 0.0 : kindRaw;
  float gcode = floor((kindV - kindInt) * 8192.0 + 0.5) - 1.0;
  vec3 glassTint = gcode < 0.0 ? vec3(1.0)
    : vec3(floor(gcode / 256.0), mod(floor(gcode / 16.0), 16.0), mod(gcode, 16.0)) / 15.0;
  vec4 albedo = mix(w, a, step(0.5, kindInt));
#if GRASS_AREAS > 0
  // a grass polygon's type (render/grass-glsl.ts): 1 manicured .. 4 meadow, in the alpha's fraction above the glass codes. All derivatives
  // and fetches here, in uniform flow
  float gT = floor((vKind - kindInt - ${GRASS_CODE_BASE.toFixed(4)}) / ${GRASS_CODE_STEP.toFixed(4)} + 0.5);
  gT = (vKind - kindInt > ${(GRASS_CODE_BASE + GRASS_CODE_STEP * 0.5).toFixed(4)} && gT > 0.5 && gT < 4.5) ? gT : 0.0;
  float gFw = length(fwidth(vWorld.xz));
  float gGrain = dot(w.rgb - texture2D(wallTex, vec2(0.5), 14.0).rgb, vec3(0.333)) * 0.5;
  float gSheen = 0.0;
#endif
#if PLAZA_AREAS > 0
  // a paved square's type (render/plaza-glsl.ts): 1 slabs, 2 setts, 3 concrete, in the alpha's fraction above the grass codes; its uvs
  // are metres along the square. The pixel size here, in uniform flow
  float pT = floor((vKind - kindInt - ${PLAZA_CODE_BASE.toFixed(4)}) / ${PLAZA_CODE_STEP.toFixed(4)} + 0.5);
  pT = (flatGround > 0.5 && vKind - kindInt > ${(PLAZA_CODE_BASE + PLAZA_CODE_STEP * 0.5).toFixed(4)} && pT > 0.5 && pT < 3.5) ? pT : 0.0;
  vec2 pFw = fwidth(vUV);
#endif
#if LITTER > 0
  // (render/litter-glsl.ts: its pixel size here, in uniform flow)
  float ltFw = length(fwidth(vWorld.xz));
  float ltGloss = 0.0;
#endif
#if FACADE_DETAIL > 1
  // the relief probe, a few centimetres up the wall: v's rate of change with height, by least squares over the
  // pixel's screen derivatives, works for the page (uv in metres) and an atlas cell alike. Out here in uniform
  // flow, because derivatives and implicit-lod fetches are undefined inside a branch.
  float hx = dFdx(vFoot.x), hy = dFdy(vFoot.x);
  float dvdh = (dFdx(vUV.y) * hx + dFdy(vUV.y) * hy) / (hx * hx + hy * hy + 1e-8);
  vec2 ruv = vUV + vec2(0.0, clamp(dvdh * F_RELIEF_M, -0.01, 0.01));
#if PAGE_ARRAY > 0
  vec4 above = texture(pageTex, vec3(ruv, pageL));
#else
  vec4 above = mix(texture2D(wallTex, ruv), texture2D(atlasTex, ruv), step(0.5, kindInt));
#endif
#endif
#if FACADE_DETAIL > 0
  // The window this pixel is in, for its dressing: where in the pane (wf, 0..1), and one random per window. An
  // atlas window is one cell, so its centre in the world is this point less the uv's offset from the cell centre,
  // carried back through the screen-space Jacobian; a page tile (kind 0: the far pages are a bay by a storey) is
  // its own window. Out here because derivatives are undefined inside a branch.
  vec2 gcell = vUV * G_ATLAS;
  vec2 wf = kindInt > 0.5 ? clamp((fract(gcell) - 0.5) / G_ART + 0.5, 0.0, 1.0) : fract(vUV);
  vec3 wpx = dFdx(vWorld), wpy = dFdy(vWorld);
  vec2 wux = dFdx(vUV), wuy = dFdy(vUV);
  float wdet = wux.x * wuy.y - wux.y * wuy.x;
  vec2 duv = kindInt > 0.5 ? vUV - (floor(gcell) + 0.5) / G_ATLAS : vec2(0.0);
  vec3 wc = abs(wdet) > 1e-14
    ? vWorld - ((wpx * wuy.y - wpy * wux.y) * duv.x + (wpy * wux.x - wpx * wuy.x) * duv.y) / wdet : vWorld;
  // which way the pane's u runs in the world (interior mapping's across-axis), from the same Jacobian
  vec3 paneU = abs(wdet) > 1e-14 ? (wpx * wuy.y - wpy * wux.y) / wdet : vec3(1.0, 0.0, 0.0);
  float winR = kindInt > 0.5 ? fHash(floor(wc.xz * 2.0) + floor(wc.y * 2.0) * vec2(17.0, 31.0))
                             : fHash(floor(vUV) + vFoot.y * 97.0);
#if FACADE_DETAIL > 1
  {
    /*
     * WINDOW DEPTH (item 4): an atlas window is a hole in the wall with the glass set back by a per-style depth. The glass seen at this
     * pixel is the one the eye ray reaches W_RECESS metres behind, so its lookup is the same cell shifted along the view (parallax); if that
     * lands off the glass the ray has hit the side of the opening, painted in the wall's own colour, shaded. Fetches stay in uniform flow:
     * the offset is a select, never a branch. Gone by F_NEAR.
     */
    vec3 rn = normalize(vNormal), rv = normalize(vWorld - eye);
    float rcos = max(dot(rv, -rn), 0.2);
    float rd = (stoneKind > 1.5 ? W_RECESS_RENDER : stoneKind > 0.5 ? W_RECESS_STONE : W_RECESS_OTHER) * (1.0 - smoothstep(F_NEAR * 0.5, F_NEAR, vDepth));
    vec3 dT = rv * (rd / rcos) + rn * rd;
    vec3 pV = abs(wdet) > 1e-14 ? (wpy * wux.x - wpx * wuy.x) / wdet : vec3(0.0, 1.0, 0.0);
    vec2 roff = vec2(dot(dT, paneU) / (dot(paneU, paneU) + 1e-6), dot(dT, pV) / (dot(pV, pV) + 1e-6));
    vec2 cc = (floor(gcell) + 0.5) / G_ATLAS;
    vec2 ruv2 = clamp(vUV + roff, cc - 0.5 * G_ART / G_ATLAS, cc + 0.5 * G_ART / G_ATLAS);
#if PAGE_ARRAY > 0
    vec4 a2 = a;   // (no atlas bound: a sampler2D on the array's unit would fail the draw)
#else
    vec4 a2 = texture2D(atlasTex, kindInt > 0.5 && kindInt < 1.5 ? ruv2 : vUV);
#endif
    bool g0 = a.a > 0.004 && a.a < 0.035, g2 = a2.a > 0.004 && a2.a < 0.035;
    if (kindInt > 0.5 && kindInt < 1.5 && g0) albedo = g2 ? a2 : vec4(a2.rgb * W_REVEAL_SHADE, max(a2.a, 0.5));
  }
#endif
#endif
  // 2 = a wrought-iron RAIL (BUGS.md #23): uv.x metres along it, uv.y 0 at its foot to 1 at its top. The
  // openwork is cut here, not modelled: a top and bottom rail, bars every 11 cm, and a band of rings at
  // mid-height, each antialiased by its own screen size — a bar thinner than a pixel coverage-fades and is
  // dropped, so a far balcony reads as its two rails and the wall behind, never as a black band.
  if (kindInt > 1.5) {
    float fu = max(fwidth(vUV.x), 1e-4);
    float fv = max(fwidth(vUV.y), 1e-4);
    float rails = max(1.0 - smoothstep(0.07 - fv, 0.07 + fv, vUV.y), smoothstep(0.9 - fv, 0.9 + fv, vUV.y));
    float bu = abs(fract(vUV.x / 0.11) - 0.5) * 0.11;
    // bars and rings are kept at least about a pixel wide, so the pattern still reads across the street
    float bw = max(0.011, 0.5 * fu);
    float bars = (1.0 - smoothstep(bw - fu, bw + fu, bu)) * step(0.62, vUV.y);
    vec2 c = vec2((fract(vUV.x / 0.44) - 0.5) * 0.44, (vUV.y - 0.36) * 0.85);
    float ring = abs(length(c) - 0.15);
    float rings = (1.0 - smoothstep(bw - fu, bw + fu, ring)) * step(0.07, vUV.y) * step(vUV.y, 0.62);
    float posts = (1.0 - smoothstep(bw - fu, bw + fu, abs(c.x))) * step(vUV.y, 0.62);
    // a bar narrower than about a pixel drops out entirely: seen edge-on, fwidth grows and the smoothstep
    // would otherwise count half the rail as iron — a black band down every side wall
    float fine = 1.0 - smoothstep(0.035, 0.06, fu);
    float cover = max(rails, max(max(bars, rings), posts) * fine);
    if (cover < 0.5) discard;
    albedo = vec4(1.0, 1.0, 1.0, 1.0);
  }

  vec3 n = normalize(vNormal);
  vec3 view = normalize(vWorld - eye);
  vec3 lit;

  // A reserved alpha band marks GLASS. Everything else uses alpha as a tint mask.
  float isGlass = step(0.004, albedo.a) * step(albedo.a, 0.035);

  if (isGlass > 0.5) {
    // Schlick fresnel: glass seen square on is a window, glass seen at a grazing angle is a mirror. This one
    // term is most of why real glass reads as glass — a flat gradient never does, however well painted.
    float cosine = clamp(dot(-view, n), 0.0, 1.0);
    float f0 = gcode < 0.0 ? G_F0 : G_F0_COAT;
#if FACADE_DETAIL > 0
    // a tower with no tint of its own: one coating for the whole building
    if (gcode < 0.0 && vFoot.y > 0.0 && fract(vFoot.y * 5.77) < glassCoat) {
      float k = floor(fract(vFoot.y * 11.31) * 6.0);
      glassTint = coatColour(k);
      gcode = 0.0;
      f0 = k > 3.5 && k < 4.5 ? G_F0_MIRROR : k > 0.5 && k < 1.5 ? G_F0_BLUE : G_F0_COAT;
    }
#endif
    float fresnel = f0 + (1.0 - f0) * pow(1.0 - cosine, 5.0);
    float shopP = 0.0;
    float shopIMk = 0.0;   // how much of the pane is a traced shop interior (render/shop-interiors.ts)

#if FACADE_DETAIL > 0
    // each pane a touch off the plane of the next, so neighbours reflect different bits of sky (real glazing is never coplanar)
    vec3 nj = normalize(n + (vec3(fract(winR * 91.7), fract(winR * 53.3), fract(winR * 17.9)) - 0.5) * 2.0 * (kindInt > 0.5 ? G_JITTER_ATLAS : G_JITTER));
#else
    vec3 nj = n;
#endif
    vec3 reflected = reflect(view, nj);
    vec3 sky = skyAt(reflected);

    // the sun, caught in the pane
    float spec = pow(max(dot(reflected, -normalize(sunDir)), 0.0), 220.0);

    // the painted pixel becomes the room behind the glass: darkened, and tinted slightly by the sky so an
    // unlit interior is cold rather than black
    vec3 interior = albedo.rgb * 0.34 + skyColour * 0.06;
    // a tinted pane: the room behind it takes the tint (scaled up, a #3d5c70 is a dark colour) and the reflection some
    float glassLum = dot(glassTint, vec3(0.299, 0.587, 0.114));
    glassTint = mix(vec3(glassLum), glassTint, G_TINT_SAT);   // a glass tint's chroma, pulled toward its grey (it read as blue paint)
    interior = gcode < 0.0 ? interior : interior * glassTint * GLASS_BODY * (1.0 + GLASS_PALE_GAIN * smoothstep(GLASS_PALE_LO, 0.9, glassLum));
    sky = gcode < 0.0 ? sky : sky * mix(vec3(1.0), glassTint * GLASS_SKY_GAIN, GLASS_SKY_MIX);
#if FACADE_DETAIL > 0
    {
      // what hangs behind the pane, lit by the daylight on this face of the building
      float r1 = fract(winR * 7.13), r2 = fract(winR * 13.7), r3 = fract(winR * 31.1);
      vec3 behind = (mix(groundColour, skyColour, 0.6) + sunColour * max(dot(n, -normalize(sunDir)), 0.0) * G_SUN_IN) * G_BEHIND;
      behind *= gcode < 0.0 ? vec3(1.0) : glassTint * 1.4;
      vec3 dress = G_SHEER * (0.94 + 0.12 * r2);
      float cover = 0.0;
      if (r1 < glassMix.x) {
        cover = G_SHEER_COVER;
#if FACADE_DETAIL > 1
        float fw = fwidth(wf.x) * G_FOLDS;
        cover *= 1.0 - G_FOLD_AMP * (0.5 + 0.5 * sin((wf.x + r3) * G_FOLDS * 6.2832)) * (1.0 - smoothstep(0.25, 0.7, fw));
#endif
      } else if (r1 < glassMix.x + glassMix.y) {
        float dw = G_DRAPE_W * (0.6 + 0.8 * r3);
        cover = 1.0 - smoothstep(dw - 0.03, dw + 0.03, min(wf.x, 1.0 - wf.x));
        dress = r2 < 0.5 ? vec3(0.86, 0.80, 0.70) : r2 < 0.7 ? vec3(0.62, 0.55, 0.48)
              : r2 < 0.85 ? vec3(0.55, 0.22, 0.20) : vec3(0.42, 0.48, 0.56);
        dress *= 0.85;
      } else if (r1 < glassMix.x + glassMix.y + glassMix.z) {
        // a blind down from the head; the atlas cell's v runs down the window, a page tile's up it
        float down = kindInt > 0.5 ? wf.y : 1.0 - wf.y;
        cover = step(down, 0.2 + 0.6 * r3);
        dress = G_BLIND * (0.88 + 0.14 * r2);
      }
      // a shop pane: centred low, or a tall ground-storey cell centred within SHOP_SLOPE_H of that (a building on a slope has its foot
      // below the pavement, so its shop windows stood above G_SHOP_H and got sheers)
      float paneH = vFoot.x + wc.y - vWorld.y;
      float cellH = abs(wdet) > 1e-14 ? length((wpy * wux.x - wpx * wuy.x) / wdet) / G_ATLAS.y : 0.0;
      float shopLow = step(0.5, kindInt) * step(kindInt, 1.5) * max(1.0 - step(G_SHOP_H, paneH), step(SHOP_CELL_H, cellH) * (1.0 - step(G_SHOP_H + SHOP_SLOPE_H, paneH)));
      shopLow = max(shopLow, 1.0 - step(G_SHOP_H, paneH));
      cover *= 1.0 - shopLow;
      vec3 room = interior * (1.0 + glassMix.w);
#if FACADE_DETAIL > 1
      // an office or tower pane (tinted or coated glass, a vertical face, above the shop windows): a room behind it
      if (gcode >= 0.0 && abs(n.y) < 0.4) {
        float pv = kindInt > 0.5 ? 1.0 - wf.y : wf.y;
        vec3 rm = roomMap(view, n, paneU, vec2(wf.x, pv), winR) * behind * 2.4;
        // after dark the room is lit or not as a whole; by day it is the daylight behind the glass
        rm *= mix(1.0, 0.45, night * (1.0 - step(0.58, fract(winR * 23.7))));
        room = mix(room, rm * mix(vec3(1.0), glassTint, 0.5), IM_AMT * (1.0 - shopLow));
      }
#endif
      interior = mix(room, dress * behind, cover);
#if SHOP_IM > 0
      // now and then an upper window is someone's flat: a traced home room behind it (render/shop-interiors.ts shopUpper)
      // (and on tinted or coated glass, an office: the odd pane whose blinds are up); a tall cell at the base is a hall's glass
      if (shopLow < 0.5 && kindInt > 0.5 && kindInt < 1.5 && abs(n.y) < 0.4) {
        bool hall = cellH >= SHOP_HALL_CELL && paneH - 0.5 * cellH < SHOP_HALL_BASE;
        vec4 su = hall ? shopHall(view, n, vFoot.x, wc) : shopUpper(view, n, wc, 1.0 - wf.y, cellH * G_ART, winR, gcode >= 0.0);
        if (hall) su.rgb *= gcode < 0.0 ? vec3(1.0) : mix(vec3(1.0), glassTint, 0.3);
        if (su.w > 0.0) {
          interior = mix(interior, su.rgb * mix(SHOP_GAIN + SHOP_DAY_IN * behind, vec3(1.0), night), su.w);
          shopIMk = su.w;
        }
      }
#endif
      // a shop window: a lit shop behind (its back and sides, goods along the bottom of the display) and the street in the glass
      shopP = step(0.5, kindInt) * step(kindInt, 1.5) * shopLow * (1.0 - step(0.4, abs(n.y)));
      if (shopP > 0.5) {
        float sv = 1.0 - wf.y;   // up the pane (an atlas cell's v runs down)
        vec3 shopRoom = roomMap(view, n, paneU, vec2(wf.x, sv), winR) * (SHOP_LIGHT * SHOP_LIGHT_AMT + behind * 0.5);
        vec3 gc = 0.5 + 0.28 * cos(6.2832 * (fract(winR * 3.31) + vec3(0.0, 0.33, 0.67)));
        float gm = fNoise(vec2(wf.x * 16.0, sv * 7.0) + winR * 40.0);
        float band = (1.0 - smoothstep(SHOP_GOODS_TOP - 0.06, SHOP_GOODS_TOP, sv)) * smoothstep(0.2, 0.28, sv);
        shopRoom = mix(shopRoom, gc * (0.35 + 0.65 * gm) * SHOP_LIGHT * (SHOP_LIGHT_AMT + 0.25), band * SHOP_GOODS);
        interior = shopRoom * (gcode < 0.0 ? vec3(1.0) : mix(vec3(1.0), glassTint, 0.3));
#if SHOP_IM > 0
        // (a hall where the building is deep enough for one, else a shop room)
        vec4 si = cellH >= SHOP_HALL_CELL ? shopHall(view, n, vFoot.x, wc) : vec4(0.0);
        if (si.w <= 0.0) si = shopInterior(view, n, vFoot.x, wc);
        vec3 im = si.rgb * mix(SHOP_GAIN + SHOP_DAY_IN * behind, vec3(1.0), night);
        interior = mix(interior, im * (gcode < 0.0 ? vec3(1.0) : mix(vec3(1.0), glassTint, 0.3)), si.w);
        shopIMk = si.w;
#endif
        vec3 street = SHOP_REFL * (mix(groundColour, skyColour, 0.5) + sunColour * 0.3);
        sky = mix(street, sky, smoothstep(0.15, 0.6, reflected.y));
      }
    }
#endif

    lit = mix(interior, sky, clamp(fresnel * 1.35, 0.0, mix(0.94, SHOP_FRESNEL_MAX, shopP))) + sunColour * spec * 1.6;

    /*
     * After dark, some of the windows are on.
     *
     * A city at night is not a dark city, it is a black city with thousands of lit windows in it, and that
     * is the entire difference between the picture at midnight and the picture at noon. Which windows are
     * lit comes from the cell the pixel is in, so a window is lit or not as a whole and stays that way —
     * flickering per pixel would look like static.
     */
    if (night > 0.01) {
      /*
       * One random per WINDOW, keyed to where the window is in the world rather than to the texel.
       *
       * Hashing the texture coordinate gave a different answer for every pixel of every pane, so each
       * window came out as a mosaic of lit and unlit speckle — static, not a city. Quantising the world
       * position to roughly a bay and a storey gives one answer per window that holds still, and gives
       * neighbouring windows different answers, which is what a lit building looks like.
       */
      vec3 cell = floor(vec3(vWorld.x, vWorld.y, vWorld.z) / vec3(2.7, 3.1, 2.7));
      float r = fract(sin(dot(cell, vec3(12.9898, 78.233, 37.719))) * 43758.5453);
      float on = step(0.58, r) * night * (1.0 - shopIMk);
      vec3 warm = vec3(1.0, 0.85, 0.60) * (0.5 + 0.5 * fract(r * 7.3));
      lit = mix(lit, warm, on * 0.9);
    }
  } else {
    // The tint mask: alpha says how much of the building's palette colour multiplies this pixel.
    //
    // Scaled down, because the pages are painted NEAR WHITE on purpose — that is what makes one brick page
    // serve every palette — and a near-white page lit by a strong sun lands on 1.0 and stays there. The
    // whole city came out high-key and flat: pale stone, pale render, pale concrete, no material reading as
    // darker than any other. This is the exposure the painted pages are actually meant to be seen at.
    vec3 base = albedo.rgb * mix(vec3(1.0), vTint, albedo.a) * 0.80;
    float roofSheen = 0.0;
#if FACADE_DETAIL > 0
    // (roofSurface takes the RAW kind, 3..6: handing it roofK drew flat roofs as slate and slate and tile as zinc)
    if (roofK > 0.5) base = roofSurface(roofK + 2.0, vTint, vWorld, n, vDepth, vUV.y, vFoot.y, roofSheen);
#endif
#if PLAZA_AREAS > 0
    if (pT > 0.5) base = plazaSurface(pT, vUV, pFw, vTint, base);
#endif
#if GRASS_AREAS > 0
    if (gT > 0.5) base = grassSurface(gT, vWorld, vDepth, view, sunDir, gFw, gGrain, gSheen);
#endif
    float wk = weathering * step(0.0005, vFoot.y) * (1.0 - flatGround);
    float h = vFoot.x;
    float onWall = (1.0 - smoothstep(0.35, 0.7, abs(n.y))) * wk;
    if (wk > 0.0) {
      float seed = vFoot.y;
      vec2 tng = normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0));
      float along = dot(vWorld.xz, tng);   // metres along the wall
      // the building's own tone and warmth
      float warm = (fract(seed * 7.31) - 0.5) * 2.0 * W_WARM;
      base *= (1.0 + W_TONE * (seed * 2.0 - 1.0) * wk) * (1.0 + vec3(warm, 0.0, -warm) * wk);
      // patches, at two scales
      float blot = wNoise(vec2(along, h) / 3.5 + seed * 17.0) * 0.65 + wNoise(vec2(along, h) / 0.9 + seed * 5.0) * 0.35;
      base *= 1.0 - W_PATCH * (blot - 0.5) * 2.0 * onWall;
      // run-off: thin streaks of varying width, each fading in and out down the wall
      float streak = pow(wNoise(vec2(along * 1.6, seed * 31.0)), 4.0) * (0.55 + 0.45 * wNoise(vec2(along * 1.6, h / 5.0 + seed * 3.0)));
      base *= 1.0 - W_STREAK * streak * onWall * step(0.3, h);
      // street grime at the foot, with a ragged top
      float edge = W_GRIME_H * (0.75 + 0.5 * wNoise(vec2(along * 1.3, seed * 9.0)));
      float grime = (1.0 - smoothstep(0.0, edge, h)) * step(-0.5, h) * onWall;
      vec3 grey = mix(base, vec3(dot(base, vec3(0.333))), W_GRIME_DESAT) * vec3(0.99, 0.96, 0.91);
      base = mix(base, grey * (1.0 - W_GRIME_DARK), grime);
    }
#if FACADE_DETAIL > 0
    // (walls of buildings only — not roofs, the ground variant, rails or anything without a foot)
    float fd = step(roofK, 0.5) * step(0.0005, vFoot.y) * (1.0 - flatGround) * (1.0 - smoothstep(0.35, 0.7, abs(n.y))) * step(kindInt, 1.5);
    if (fd > 0.0) {
      float seed = vFoot.y;
      vec2 tg = normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0));
      vec2 q = vec2(dot(vWorld.xz, tg), h);   // metres along the wall, and up it
      float kStone = step(0.5, stoneKind) * step(stoneKind, 1.5);
      float kRender = step(1.5, stoneKind);
      float near = 1.0 - smoothstep(F_NEAR * 0.5, F_NEAR, vDepth);
      float amt = mix(0.5, 1.0, kStone + kRender);
      // bedding: long low blotches, lighter and darker, warmer and cooler
      float bed = fNoise(q / vec2(2.6, 0.8) + seed * 19.0) * 0.6 + fNoise(q / vec2(0.9, 0.35) + seed * 7.0) * 0.4 - 0.5;
      base *= 1.0 + 2.0 * F_MOTTLE * bed * amt;
      base *= 1.0 + vec3(1.0, 0.2, -1.0) * (2.0 * F_HUE * (fNoise(q / 4.3 + seed * 3.0) - 0.5) * amt);
      // the page's own painted courses, each a slightly different stone (a joint every 1/pageCourses of the page)
      if (kindInt < 0.5 && pageCourses > 0.0) {
        float row = floor(fract(vUV.y) * pageCourses) + floor(vUV.y) * 17.0;
        float t = (fHash(vec2(row, seed * 101.0)) - 0.5) * 2.0 * F_COURSE + (fNoise(vec2(q.x / 1.1, row * 3.1)) - 0.5) * 2.0 * F_BLOCK;
        base *= 1.0 + t * kStone * near;
      }
#if FACADE_DETAIL > 1
      // the black crust of a front never cleaned: broad grey drifts, on some buildings and not others
      float crust = smoothstep(F_SOOT_COVER, F_SOOT_COVER + 0.2, fNoise(q / vec2(3.0, 5.0) + seed * 41.0))
        * (0.35 + 0.65 * fNoise(vec2(q.x / 0.7, q.y / 6.0) + seed * 23.0))   // run down the wall in streaks
        * kStone * step(1.0 - F_SOOT_ODDS, fract(seed * 13.7));
      base = mix(base, mix(base, vec3(dot(base, vec3(0.333))), F_SOOT_DESAT) * (1.0 - F_SOOT), crust);
      base *= 1.0 + (fNoise(q / 0.12 + seed * 5.0) - 0.5) * 2.0 * F_GRAIN * kRender * near;
      // relief: luminance as height, lit from above — a joint under a block is in its shade, a block's top edge catches the light
      float rel = (dot(above.rgb, vec3(0.3, 0.59, 0.11)) - dot(albedo.rgb, vec3(0.3, 0.59, 0.11))) * F_RELIEF;
      base *= 1.0 - clamp(rel, -F_RELIEF_MAX, F_RELIEF_MAX) * near * (1.0 - isGlass);
#endif
    }
#endif
#if LITTER > 0
    /*
     * LITTER (render/litter-glsl.ts): a pavement's on the walks; on the areas mesh by the grass type (none: a paved square's),
     * graffiti on the lowest few metres of a building's walls
     */
#if LITTER_SITE != 0
    {
      float ltSite = ${SITE.pavement}.0;
#if LITTER_SITE > 0
      ltSite = float(LITTER_SITE);
#elif GRASS_AREAS > 0
      ltSite = gT > 3.5 ? ${SITE.meadow}.0 : gT > 2.5 ? ${SITE.verge}.0 : gT > 1.5 ? ${SITE.lawn}.0 : gT > 0.5 ? ${SITE.manicured}.0 : ${SITE.pavement}.0;
#endif
      ltGloss = litterGround(vWorld.xz, vDepth, ltSite, 0.0, ltFw, 0.0, base);
    }
#endif
#if LITTER_WALLS > 0
    if (vFoot.y > 0.0005 && abs(n.y) < 0.35 && isGlass < 0.5 && kindInt < 1.5 && roofK < 0.5) {
      vec2 ltT = normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0));
      base = litterWall(vWorld.xz, vec2(dot(vWorld.xz, ltT), vFoot.x), vFoot.y, step(0.5, stoneKind) * step(stoneKind, 1.5), vDepth, base);
    }
#endif
#endif
    float sun = max(dot(n, -normalize(sunDir)), 0.0);
    // a hemisphere term so north-facing walls are sky-lit rather than black
    float up = n.y * 0.5 + 0.5;
    lit = base * (mix(groundColour, skyColour, up) + sunColour * sun);
    if (roofSheen > 0.0) lit += sunColour * pow(max(dot(n, normalize(-normalize(sunDir) - view)), 0.0), ROOF_SHEEN_POW) * roofSheen;
#if LITTER > 0
    if (ltGloss > 0.0) lit += sunColour * pow(max(dot(n, normalize(-normalize(sunDir) - view)), 0.0), 40.0) * ltGloss * 0.7;
#endif
    // the sunlit street lights the bottom of the walls from below
    if (wk > 0.0) lit += base * sunColour * groundColour * W_BOUNCE * exp(-max(h, 0.0) / W_BOUNCE_H) * onWall;
    // the glow a lit street throws back onto the walls above it
    if (night > 0.01) lit += base * vec3(0.16, 0.13, 0.09) * night;
#if GRASS_AREAS > 0
    lit += base * sunColour * gSheen;
#endif
  }

  float fog = 1.0 - exp(-vDepth * fogDensity);
  gl_FragColor = vec4(mix(lit, fogColour, clamp(fog, 0.0, 1.0)), 1.0);
}
`

let registered = false

/** How a vertex says which page it wants; written into the alpha of the colour attribute. */
export const KIND_WALL = 0
export const KIND_ATLAS = 1
/** a wrought-iron rail, its openwork cut in the shader: uv.x in metres along, uv.y 0→1 up */
export const KIND_RAIL = 2

export interface SkyLook {
  sun: Vector3
  sunColour: Color3
  skyColour: Color3
  groundColour: Color3
  fogColour: Color3
  fogDensity: number
  /** what a window reflects looking up, and at the horizon */
  zenith: Color3
  horizon: Color3
}

/**
 * A brighter sun and a darker sky, which is what gives a street its shape.
 *
 * The first values had a strong ambient and a modest sun, so every surface came out at roughly the same
 * brightness whichever way it faced — a city with no light direction in it, which reads as washed out and
 * flat however good the textures are. A sun that clearly beats the ambient puts one side of every street in
 * light and the other in shade, and that contrast is most of what makes a photograph of a city look like
 * one.
 */
/**
 * The four times of day, and why they are a LAUNCH setting rather than a clock.
 *
 * Every static shadow in the city is baked into its tile as geometry, which is what makes shadows
 * affordable without teaching a dozen hand-written shaders to sample a shadow map. The price of that is
 * that the sun cannot move during a ride: moving it would mean rebuilding every tile. Choosing the hour at
 * the start costs nothing, changes the whole look of the city, and is honest about the limitation instead
 * of pretending to a day/night cycle that the renderer cannot actually do.
 *
 * Night is the one that earns its place. A city at night is not a dark city — it is a black city with
 * thousands of lit windows in it, and that is a completely different picture from the same streets at noon.
 */
export type TimeOfDay = 'dawn' | 'day' | 'dusk' | 'night'

const LOOKS: Record<TimeOfDay, SkyLook & { night: number }> = {
  dawn: {
    sun: new Vector3(-0.80, -0.30, 0.52),
    sunColour: new Color3(1.32, 0.88, 0.62),
    skyColour: new Color3(0.40, 0.40, 0.52),
    groundColour: new Color3(0.20, 0.18, 0.19),
    fogColour: new Color3(0.82, 0.72, 0.68),
    fogDensity: 0.0026,
    zenith: new Color3(0.34, 0.44, 0.74),
    horizon: new Color3(0.95, 0.76, 0.62),
    night: 0.25,
  },
  day: {
    sun: new Vector3(-0.42, -0.72, 0.55),
    sunColour: new Color3(1.16, 1.05, 0.87),
    skyColour: new Color3(0.42, 0.47, 0.58),
    groundColour: new Color3(0.22, 0.21, 0.19),
    fogColour: new Color3(0.72, 0.76, 0.82),
    fogDensity: 0.0012,
    zenith: new Color3(0.40, 0.55, 0.82),
    horizon: new Color3(0.80, 0.85, 0.92),
    night: 0,
  },
  dusk: {
    sun: new Vector3(0.84, -0.22, -0.48),
    sunColour: new Color3(1.40, 0.74, 0.44),
    skyColour: new Color3(0.36, 0.34, 0.46),
    groundColour: new Color3(0.17, 0.15, 0.17),
    fogColour: new Color3(0.72, 0.58, 0.58),
    fogDensity: 0.0030,
    zenith: new Color3(0.24, 0.30, 0.60),
    horizon: new Color3(0.96, 0.62, 0.42),
    night: 0.55,
  },
  night: {
    // the "sun" is the moon: weak, cold, and high enough to give the streets some shape
    sun: new Vector3(-0.35, -0.80, 0.48),
    sunColour: new Color3(0.20, 0.23, 0.34),
    skyColour: new Color3(0.10, 0.12, 0.19),
    groundColour: new Color3(0.05, 0.05, 0.07),
    fogColour: new Color3(0.10, 0.11, 0.17),
    fogDensity: 0.0042,
    zenith: new Color3(0.03, 0.04, 0.09),
    horizon: new Color3(0.13, 0.14, 0.22),
    night: 1,
  },
}

/** How lit the windows are: 0 by day, 1 at night. Read by the facade and cartoon shaders. */
export let NIGHT = 0

/**
 * Choose the hour. Must be called BEFORE anything is built, because the materials read these values when
 * they are created and the shadows are baked with this sun.
 */
export function setTimeOfDay(when: TimeOfDay): void {
  const l = LOOKS[when]
  DAYLIGHT.sun.copyFrom(l.sun)
  DAYLIGHT.sunColour.copyFrom(l.sunColour)
  DAYLIGHT.skyColour.copyFrom(l.skyColour)
  DAYLIGHT.groundColour.copyFrom(l.groundColour)
  DAYLIGHT.fogColour.copyFrom(l.fogColour)
  DAYLIGHT.zenith.copyFrom(l.zenith)
  DAYLIGHT.horizon.copyFrom(l.horizon)
  DAYLIGHT.fogDensity = l.fogDensity
  NIGHT = l.night
}

/**
 * Weather, layered ON TOP of the hour rather than multiplied into it.
 *
 * Four times of day and three weathers is twelve looks to hand-tune and keep consistent, which is a table
 * nobody maintains. A weather is instead a MODIFIER applied after `setTimeOfDay`: overcast does the same
 * thing to dusk that it does to noon, because what overcast physically is does not depend on the hour — the
 * sun stops being a point and becomes the whole sky. So direct light goes down hard, ambient goes up, every
 * colour loses its saturation, and the fog thickens.
 *
 * Rain is overcast plus water on the ground, and the water is the part that matters. A dry street is a
 * diffuse surface and lighting it well is a matter of texture; a wet one is a MIRROR, and suddenly the road
 * carries the sky, the lamps and the headlights in it. That is the single biggest change to how a street
 * looks that this renderer can make, which is why it is worth more than another facade style.
 *
 * Like the hour, this must be set BEFORE anything is built.
 */
export type Weather = 'clear' | 'overcast' | 'rain'

/** How wet the ground is: 0 dry, 1 standing water. Read by the road shader. */
export let WETNESS = 0
/** How flat the light is: 0 direct sun, 1 a sky-wide softbox. Read by the shadows. */
export let OVERCAST = 0

/** Pull a colour towards its own luminance, then scale it. */
function flatten(c: Color3, desaturate: number, gain: number): void {
  const l = c.r * 0.30 + c.g * 0.59 + c.b * 0.11
  c.r = (c.r + (l - c.r) * desaturate) * gain
  c.g = (c.g + (l - c.g) * desaturate) * gain
  c.b = (c.b + (l - c.b) * desaturate) * gain
}

export function setWeather(w: Weather): void {
  WETNESS = w === 'rain' ? 1 : 0
  OVERCAST = w === 'clear' ? 0 : 1
  if (w === 'clear') return
  const d = DAYLIGHT
  // the sun loses; the sky wins. Both halves matter — cutting the sun alone just makes a dark city.
  flatten(d.sunColour, 0.88, 0.30)
  flatten(d.skyColour, 0.72, 1.38)
  flatten(d.groundColour, 0.65, 1.18)
  flatten(d.fogColour, 0.78, 0.94)
  flatten(d.zenith, 0.70, 0.86)
  flatten(d.horizon, 0.78, 0.90)
  d.fogDensity *= w === 'rain' ? 3.2 : 2.1
}

export const DAYLIGHT: SkyLook = {
  sun: new Vector3(-0.42, -0.72, 0.55),
  // Warm sun, cool sky: the two together are what give stone its colour. A neutral sun and a grey ambient
  // average out to grey, which is what "washed out" actually looks like.
  /*
   * Warm sun, cool sky — the two together are what give stone its colour, where a neutral sun against a grey
   * ambient averages out to grey. But the ambient has to stay high enough to READ: cut too far, the shaded
   * side of a street goes almost black, and a city where one side of every road is unreadable is not
   * dramatic, it is broken. This is the balance: a sun that clearly wins, over an ambient you can still see
   * a facade in.
   */
  sunColour: new Color3(1.16, 1.05, 0.87),
  skyColour: new Color3(0.42, 0.47, 0.58),
  groundColour: new Color3(0.22, 0.21, 0.19),
  fogColour: new Color3(0.72, 0.76, 0.82),
  fogDensity: 0.0012,
  zenith: new Color3(0.40, 0.55, 0.82),
  horizon: new Color3(0.80, 0.85, 0.92),
}

/**
 * Detailed facades (the shader's F_ constants): 0 off, 1 arithmetic only, 2 full. Also read by cartoon-material.ts for
 * the landmarks' stone and render. Set before the first material is made (game.ts, from Menu → Settings → Graphics).
 */
export let FACADE_DETAIL = 2
export function setFacadeDetail(level: number): void { FACADE_DETAIL = level }

/**
 * What each wall page is made of, for FACADE_DETAIL: [1 dressed stone | 2 render, courses painted in one page]. The
 * course counts are the pages' own joint pitch (haussmann a joint every 56 px of 512, classical and brownstone 73, opera 128).
 */
const STONE_PAGES: Record<string, [number, number]> = {
  haussmann: [1, 512 / 56], classical: [1, 512 / 73], brownstone: [1, 512 / 73], opera: [1, 4],
  marais: [2, 0], stucco: [2, 0], presidioStucco: [2, 0],
}

/**
 * What hangs behind each style's windows, for FACADE_DETAIL: [sheer, drapes drawn back, blind] odds per pane, how much
 * brighter an undressed room reads (lit offices), and the odds a building with no glass tint gets coated glass.
 * Keyed by wall page, so a style that borrows another's paintings (Style.art) borrows its glass too.
 */
type GlassLook = [number, number, number, number, number]
const GLASS_DEFAULT: GlassLook = [0.25, 0.1, 0.35, 0, 0]
const GLASS_LOOKS: Record<string, GlassLook> = {
  // Paris: white voile behind most French windows, a few heavier curtains, blinds rare (the shutters do that)
  haussmann: [0.55, 0.15, 0.04, 0, 0], classical: [0.5, 0.15, 0.06, 0, 0],
  marais: [0.45, 0.18, 0.04, 0, 0], vosges: [0.45, 0.18, 0.04, 0, 0],
  parismodern: [0.35, 0.08, 0.3, 0, 0.1], opera: [0, 0, 0, 0.2, 0], operaGlass: [0, 0, 0, 0.2, 0],
  // SF and the old American cities: lace and blinds at every height
  victorian: [0.35, 0.12, 0.3, 0, 0], edwardian: [0.35, 0.12, 0.3, 0, 0], brownstone: [0.35, 0.12, 0.3, 0, 0],
  // the modern: vertical and roller blinds, bright rooms, coated glass on the larger ones
  bauhaus: [0.15, 0.08, 0.35, 0.1, 0.35], brutalist: [0.1, 0.05, 0.35, 0.1, 0.3],
  towerblock: [0.25, 0.1, 0.35, 0, 0.05], chicago: [0.05, 0.05, 0.35, 0.25, 0.2],
  skyscraper: [0, 0, 0.35, 0.35, 0.8],
}

/**
 * One material per style, because each style has its own wall page. Cached, since a city has seven of them
 * and several thousand buildings.
 */
export function facadeMaterial(scene: Scene, styleId: string, assetBase: string,
                               variant = ''): ShaderMaterial {
  const name = `facade:${styleId}${variant ? `:${variant}` : ''}`
  const existing = scene.materials.find((m) => m.name === name)
  if (existing) return existing as ShaderMaterial

  if (!registered) {
    Effect.ShadersStore['facadeVertexShader'] = VERTEX
    Effect.ShadersStore['facadeFragmentShader'] = FRAGMENT
    registered = true
  }

  // litter (render/litter-glsl.ts): the areas mesh decides per fragment (-1), the walks are pavement; walls get graffiti,
  // but not a far stand-in's
  const litterSite = variant === 'ground' ? -1 : variant === 'pavement' ? SITE.pavement : SITE.none
  const litterWalls = !variant && !styleId.endsWith('-far')
  // shop interiors (render/shop-interiors.ts): a near wall's material, High facade detail, WebGL2 (a texture array)
  const shopIM = litterWalls && FACADE_DETAIL > 1 && ((scene.getEngine() as unknown as { webGLVersion?: number }).webGLVersion ?? 1) >= 2
  const mat = new ShaderMaterial(name, scene, 'facade', {
    attributes: ['position', 'normal', 'uv', 'color', 'uv2'],
    uniforms: ['world', 'worldViewProjection', 'vpRel', 'camPos', 'sunDir', 'sunColour', 'skyColour', 'groundColour',
      'fogColour', 'fogDensity', 'eye', 'zenith', 'horizon', 'night', 'flatGround', 'weathering', 'stoneKind', 'pageCourses', 'glassMix', 'glassCoat',
      ...LITTER_UNIFORMS, ...GRASS_UNIFORMS, ...(shopIM ? ['shopFronts', 'shopMix', 'shopTradeN', 'shopHome0', 'shopOffice', 'shopHall0'] : [])],
    samplers: ['wallTex', 'atlasTex', ...litterSamplers(litterWalls, litterSite), ...(shopIM ? ['shopTex'] : [])],
    defines: [`#define FACADE_DETAIL ${FACADE_DETAIL}`, `#define GRASS_DETAIL ${getGrassDetail()}`,
      `#define GRASS_AREAS ${variant === 'ground' && getGrassDetail() > 0 ? 1 : 0}`,
      // paved squares (render/plaza-glsl.ts): the ground variant, with facade detail on
      `#define PLAZA_AREAS ${variant === 'ground' && FACADE_DETAIL > 0 ? 1 : 0}`,
      ...litterDefines(litterSite, litterWalls), '#define PAGE_ARRAY 0', `#define SHOP_IM ${shopIM ? 1 : 0}`],
  })
  bindLitter(mat, scene, litterWalls, litterSite)
  if (variant === 'ground') bindGrass(mat)
  if (shopIM) bindShopInteriors(mat, scene, assetBase)
  bindCameraRelative(mat, scene)
  const [kind, courses] = STONE_PAGES[wallPageOf(styleId).replace(/-far$/, '')] ?? [0, 0]
  mat.setFloat('stoneKind', kind)
  mat.setFloat('pageCourses', courses)
  const [sheer, drapes, blind, room, coat] = GLASS_LOOKS[wallPageOf(styleId).replace(/-far$/, '')] ?? GLASS_DEFAULT
  mat.setVector4('glassMix', new Vector4(sheer, drapes, blind, room))
  mat.setFloat('glassCoat', coat)

  // (a style that borrows another's paintings binds that one's page: facade.ts `Style.art`)
  // (KTX2 on the desktop tier where the GPU keeps it compressed, PNG otherwise: render/facade-ktx2.ts)
  const engine = scene.getEngine() as Engine
  const wall = anisotropic(new Texture(facadeTexUrl(engine, assetBase, `walls/${wallPageOf(styleId)}`), scene, false, false))
  wall.wrapU = Texture.WRAP_ADDRESSMODE
  wall.wrapV = Texture.WRAP_ADDRESSMODE
  const atlas = anisotropic(new Texture(facadeTexUrl(engine, assetBase, 'atlas'), scene, false, false))
  // clamped, so a cell cannot sample its neighbour even before the 8 px bleed margin is reached
  atlas.wrapU = Texture.CLAMP_ADDRESSMODE
  atlas.wrapV = Texture.CLAMP_ADDRESSMODE

  mat.setTexture('wallTex', wall)
  mat.setTexture('atlasTex', atlas)
  applyLook(mat, DAYLIGHT)
  mat.setFloat('flatGround', variant === 'ground' ? 1 : 0)
  // far overhead until the first frame supplies the real eye, so nothing is discarded before then
  mat.setVector3('eye', new Vector3(0, 1e5, 0))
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
  return mat
}

/**
 * ONE MATERIAL FOR EVERY STYLE'S PAGE (2026-12-09, perf). The massing beyond the full ring (render/fringe.ts) drew a
 * wall mesh and a roof mesh per style per tile — 541 draws a frame in SF, most of the city's — only because each style
 * binds its own page. Here every page of a set is a layer of one texture array, and a vertex names its layer in the
 * colour's alpha, layer * PAGE_STRIDE + kind (massing is walls of kind 0 and roofs of 3..6, no glass codes). The per-style uniforms that
 * matter without a foot channel (glassMix) go by layer; stoneKind, pageCourses, glassCoat and the wall litter all
 * need a foot (uv2) massing never has, so they are off here as they were in effect there.
 *
 * The pages are read back from the PNGs (`readPixels`: the same bytes; a canvas would premultiply, and glass is alpha
 * 1..9 with colour under alpha 0; a KTX2 page is block-compressed and cannot be read back, so the array always takes
 * the PNG, which is also what the per-style path loads while FACADE_KTX2_DEFAULT is off), so the look is the same texel for texel —
 * the roofs' 512 pages come in box-halved, which is their mip 1 (a roof is 2.4 m a page, never near enough for mip 0).
 * The material is not ready, so draws nothing, until the array is built. WebGL2 only: null on WebGL1.
 */
export type PageSet = 'far' | 'roof'
/** a vertex's alpha in a page set: layer * PAGE_STRIDE + kind (kinds 0..6) */
export const PAGE_STRIDE = 8
/** texels a side for each set's layers (the far pages are 256, the wall pages 512) */
const PAGE_PX: Record<PageSet, number> = { far: 256, roof: 256 }
const PAGE_SUFFIX: Record<PageSet, string> = { far: '-far', roof: '' }
/** ms to wait for the pages before building the array with what came (a page that never loads is left flat grey) */
const PAGE_WAIT_MS = 20000
const pageMaps = new Map<PageSet, Map<string, number>>()

/** the set's pages, each its layer: every style's page, borrowed art once */
function pageLayers(set: PageSet): Map<string, number> {
  let m = pageMaps.get(set)
  if (!m) {
    m = new Map()
    for (const st of STYLES) {
      const page = wallPageOf(`${st.id}${PAGE_SUFFIX[set]}`)
      if (!m.has(page)) m.set(page, m.size)
    }
    pageMaps.set(set, m)
  }
  return m
}

/** a style's layer in the set, or −1 when it has none (draw it the per-style way) */
export function pageLayer(set: PageSet, styleId: string): number {
  return pageLayers(set).get(wallPageOf(`${styleId}${PAGE_SUFFIX[set]}`)) ?? -1
}

/** box-resample an RGBA page (w × h) into layer `layer` of a px × px array; an exact halving is the GPU's own mip */
function resampleInto(dst: Uint8Array, layer: number, px: number, src: ArrayBufferView, w: number, h: number): void {
  const s = new Uint8Array(src.buffer, src.byteOffset, src.byteLength)
  if (s.length < w * h * 4) return
  const base = layer * px * px * 4
  for (let y = 0; y < px; y++) {
    const y0 = Math.floor(y * h / px), y1 = Math.max(y0 + 1, Math.floor((y + 1) * h / px))
    for (let x = 0; x < px; x++) {
      const x0 = Math.floor(x * w / px), x1 = Math.max(x0 + 1, Math.floor((x + 1) * w / px))
      const n = (y1 - y0) * (x1 - x0)
      for (let c = 0; c < 4; c++) {
        let sum = 0
        for (let yy = y0; yy < y1; yy++) for (let xx = x0; xx < x1; xx++) sum += s[(yy * w + xx) * 4 + c]
        dst[base + (y * px + x) * 4 + c] = Math.round(sum / n)
      }
    }
  }
}

export function facadePagesMaterial(scene: Scene, set: PageSet, assetBase: string): ShaderMaterial | null {
  const engine = scene.getEngine() as unknown as { webGLVersion?: number }
  if ((engine.webGLVersion ?? 1) < 2) return null
  const name = `facade:pages-${set}`
  const existing = scene.materials.find((m) => m.name === name)
  if (existing) return existing as ShaderMaterial
  if (!registered) {
    Effect.ShadersStore['facadeVertexShader'] = VERTEX
    Effect.ShadersStore['facadeFragmentShader'] = FRAGMENT
    registered = true
  }
  const pages = [...pageLayers(set).keys()]
  const mat = new ShaderMaterial(name, scene, 'facade', {
    attributes: ['position', 'normal', 'uv', 'color', 'uv2'],
    uniforms: ['world', 'worldViewProjection', 'vpRel', 'camPos', 'sunDir', 'sunColour', 'skyColour', 'groundColour',
      'fogColour', 'fogDensity', 'eye', 'zenith', 'horizon', 'night', 'flatGround', 'weathering', 'stoneKind', 'pageCourses', 'glassMixes', 'glassCoat',
      ...LITTER_UNIFORMS],
    samplers: ['pageTex', ...litterSamplers(false, SITE.none)],
    defines: [`#define FACADE_DETAIL ${FACADE_DETAIL}`, `#define GRASS_DETAIL ${getGrassDetail()}`, '#define GRASS_AREAS 0', '#define PLAZA_AREAS 0',
      ...litterDefines(SITE.none, false), '#define PAGE_ARRAY 1', '#define SHOP_IM 0', `#define PAGE_LAYERS ${pages.length}`,
      `#define PAGE_STRIDE ${PAGE_STRIDE.toFixed(1)}`],
  })
  bindLitter(mat, scene, false, SITE.none)
  bindCameraRelative(mat, scene)
  mat.setFloat('stoneKind', 0)
  mat.setFloat('pageCourses', 0)
  mat.setFloat('glassCoat', 0)
  mat.setArray4('glassMixes', pages.flatMap((p) => (GLASS_LOOKS[p.replace(/-far$/, '')] ?? GLASS_DEFAULT).slice(0, 4)))
  applyLook(mat, DAYLIGHT)
  mat.setFloat('flatGround', 0)
  mat.setVector3('eye', new Vector3(0, 1e5, 0))
  mat.backFaceCulling = true
  mat.depthFunction = Constants.LEQUAL

  // nothing drawn until the array is there
  let loaded = false
  const isReady = mat.isReady.bind(mat)
  // (the base first, so the shader compiles while the pages load)
  mat.isReady = ((...a: Parameters<typeof isReady>) => isReady(...a) && loaded) as typeof mat.isReady
  const px = PAGE_PX[set]
  // flat pale grey, mask 1, for a page that does not arrive
  // (let, and dropped once uploaded: the closure kept 6 MB a page set alive for the session — docs/MAP-MEMORY.md; Babylon keeps its own
  //  copy only where it restores lost contexts)
  let data: Uint8Array | null = new Uint8Array(px * px * 4 * pages.length).fill(204)
  for (let i = 3; i < data.length; i += 4) data[i] = 255
  const textures: Texture[] = []
  let left = pages.length
  let got = 0
  const finish = (): void => {
    if (loaded || scene.isDisposed || !data) return
    if (got < pages.length) console.warn(`facade pages (${set}): ${pages.length - got} of ${pages.length} pages missing, left flat grey`)
    try {
      const tex = anisotropic(new RawTexture2DArray(data, px, px, pages.length, Constants.TEXTUREFORMAT_RGBA, scene, true, false,
        Texture.TRILINEAR_SAMPLINGMODE))
      tex.wrapU = Texture.WRAP_ADDRESSMODE
      tex.wrapV = Texture.WRAP_ADDRESSMODE
      mat.setTexture('pageTex', tex)
    } catch (e) {
      console.warn(`facade pages (${set}): no texture array`, e)
    }
    loaded = true
    data = null
    for (const t of textures) t.dispose()
  }
  const done = (): void => { if (--left === 0) finish() }
  setTimeout(finish, PAGE_WAIT_MS)
  pages.forEach((page, layer) => {
    // the per-style material's own arguments, so with PNG pages this is the same (cached) texture
    const t: Texture = new Texture(`${assetBase}walls/${page}.png`, scene, false, false, Texture.TRILINEAR_SAMPLINGMODE, () => {
      const size = t.getSize()
      const read = t.readPixels()
      if (!read) { done(); return }
      read.then((pix) => { if (data) { resampleInto(data, layer, px, pix, size.width, size.height); got++ } }).catch(() => {}).finally(done)
    }, () => done())
    textures.push(t)
  })
  return mat
}

/** Weathering strength, 0..1 (the shader's W_ constants say what it does); set before the first facade material is made. */
let WEATHERING = 1
export function setWeathering(v: number, scene?: Scene): void {
  WEATHERING = v
  if (scene) for (const m of scene.materials) if (m.name.startsWith('facade:')) (m as ShaderMaterial).setFloat('weathering', v)
}

export function applyLook(mat: ShaderMaterial, look: SkyLook): void {
  mat.setFloat('weathering', WEATHERING)
  mat.setVector3('sunDir', look.sun)
  mat.setColor3('sunColour', look.sunColour)
  mat.setColor3('skyColour', look.skyColour)
  mat.setColor3('groundColour', look.groundColour)
  mat.setColor3('fogColour', look.fogColour)
  mat.setFloat('fogDensity', look.fogDensity)
  mat.setColor3('zenith', look.zenith)
  mat.setColor3('horizon', look.horizon)
  mat.setFloat('night', NIGHT)
}

/**
 * Glass needs to know where the eye is, so this has to be fed every frame rather than set once. Babylon's
 * `ShaderMaterial` has no automatic for it when the camera is driven by hand, as the chase camera is.
 *
 * Wet road needs it for the same reason: a reflection is a function of the angle you look at it from, and
 * an eye that never moves gives a mirror painted onto the tarmac.
 */
export function updateEye(scene: Scene, eye: Vector3): void {
  for (const m of scene.materials) {
    // road materials use it too: for the wet mirror, and to refuse to draw the ground from underneath
    if (m.name.startsWith('facade:') || m.name.startsWith('road:')) (m as ShaderMaterial).setVector3('eye', eye)
  }
}
