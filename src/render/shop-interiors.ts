/**
 * SHOP INTERIORS in the facade shader (FACADE_DETAIL 2, near only). A ground-floor shop window within SHOP_IM_FAR of
 * the eye shows a traced room (tools/shop-interiors, render/shop-interiors-layout.ts): one room per shop, not per pane,
 * keyed to its place along the wall, so a three-pane shopfront looks into one shop.
 *
 * Which trade: the shops that carry a sign (signs.ts: real names, invented ones) register here with the trade read
 * from their name, and the nearest SHOP_N to the eye go to the shader each frame as a uniform list; a window by one of
 * them shows its trade, centred on its sign. Every other shopfront is cut into SHOP_SEG-metre shops along its wall,
 * each a trade drawn from the region's TRADE_MIX by hash. Cost: past SHOP_IM_FAR nothing (the old lit-box look);
 * inside it, a list scan and two explicit-LOD fetches per shop-window pixel.
 */
import { Constants } from '@babylonjs/core/Engines/constants'
import type { ShaderMaterial } from '@babylonjs/core/Materials/shaderMaterial'
import { RawTexture2DArray } from '@babylonjs/core/Materials/Textures/rawTexture2DArray'
import { Texture } from '@babylonjs/core/Materials/Textures/texture'
import type { Vector3 } from '@babylonjs/core/Maths/math.vector'
import type { Scene } from '@babylonjs/core/scene'
import { HALL, HALL_D, HALL_H, HALL_W, HOME0, LAYER_PX, OFFICE, MID_D, MID_H, ROOM_D, ROOM_H, ROOM_K, SHEET_COLS, TRADES, TRADE_MIX, cellOf, tradeOf, type ShopRegion } from './shop-interiors-layout.ts'

/** fronts sent to the shader */
export const SHOP_N = 24
/** metres: the interior is drawn nearer than this, fading out over its last quarter */
export const SHOP_IM_FAR = 70
/** a front further than this from the eye is not worth a list slot */
const SHOP_LIST_R = 90

export const SHOP_IM_GLSL = `
uniform sampler2DArray shopTex;
// x, z, trade, half-width (metres along the wall); trade < 0 = unused
uniform vec4 shopFronts[${SHOP_N}];
// the region's trade odds, cumulative, 1 at the last
uniform float shopMix[24];
uniform float shopTradeN;
// the first trade that is a flat (layout HOME0), and the office (layout OFFICE)
uniform float shopHome0;
uniform float shopOffice;
// the first of the two halls (layout HALL: lobby, mall)
uniform float shopHall0;
#define SHOP_IM_FAR ${SHOP_IM_FAR.toFixed(1)}
#define SHOP_ROOM_H ${ROOM_H.toFixed(3)}
#define SHOP_ROOM_D ${ROOM_D.toFixed(3)}
#define SHOP_K ${ROOM_K.toFixed(3)}
#define SHOP_MID ${(MID_D / ROOM_D).toFixed(4)}
#define SHOP_MID_H ${(MID_H / ROOM_H).toFixed(4)}
// an unsigned shopfront's shops, metres along the wall
#define SHOP_SEG 5.0
// a signed shop's room, at least this wide, at most SHOP_W_MAX
#define SHOP_W_MIN 3.2
#define SHOP_W_MAX 8.0
// -1 flips the rooms left for right (lettering reads backwards)
#define SHOP_MIRROR 1.0
// texels a pixel per metre of distance, roughly: lod = log2(depth · this)
#define SHOP_LOD_K 0.11
// the traced room's brightness, by day
#define SHOP_GAIN 0.8
// …plus this much of the daylight on the face
#define SHOP_DAY_IN 0.15
// an open shop after dark
#define SHOP_NIGHT 1.15
// by day each room's lights sit at a random level in this range: some shops dark or shut
#define SHOP_LIT_MIN 0.0
#define SHOP_LIT_MAX 0.75
// odds a shop is open after dark
#define SHOP_OPEN_NIGHT 0.55
// a closed one: a dim night light
#define SHOP_CLOSED 0.06
// odds a flat's light is on after dark, and how bright (a living room, not a shop)
#define SHOP_HOME_ON 0.5
#define SHOP_HOME_NIGHT 0.7
// odds a flat has sheers drawn, and how much they hide
#define SHOP_HOME_SHEER 0.4
#define SHOP_HOME_SHEER_K 0.72
// odds a room keeps the walls it was traced with; how far a repaint pulls to its colour; the darkest repaint (× the traced value)
#define SHOP_PAINT_KEEP 0.25
// the share of upper-storey windows that show a flat, the room width a pane looks into (m), its sill height (m)
#define SHOP_HALL_W ${HALL_W.toFixed(1)}
#define SHOP_HALL_H ${HALL_H.toFixed(1)}
#define SHOP_HALL_D ${HALL_D.toFixed(1)}
// an atlas cell this tall (m) at the building's base is a hall's glass (a lobby, a mall), not a shop's
#define SHOP_HALL_CELL 4.5
// the depth behind a wall (m) that gets a shop or flat room (squashed to fit, down to half its depth), and a hall
#define SHOP_MIN_D 3.0
// a room drawn this much shallower than the building, for its back wall
#define SHOP_BACK 0.3
#define SHOP_HALL_MIN_D 11.0
// …if its foot is within this of the building's foot (m)
#define SHOP_HALL_BASE 1.5
#define SHOP_UPPER 0.05
// the share of an office tower's panes (tinted or coated glass) that show the traced office
#define SHOP_UPPER_OFFICE 0.12
#define SHOP_UPPER_W 4.0
#define SHOP_SILL 0.9
#define SHOP_PAINT_SAT 0.4
#define SHOP_PAINT_DARK 0.6
// The room behind a shop window at this pixel: rgb, and in w how much of it to use (0 past SHOP_IM_FAR).
// the room's colour along a view ray: box in its own units (x, y −1..1, z 0..1), from o; its front cut-out over it;
// its walls repainted per room; lit for the time of day (open or closed, a shop or a flat)
vec3 shopRoomRay(vec3 o, vec3 v, float trade, float rid, float lod) {
  float sx = v.x > 0.0 ? (1.0 - o.x) / v.x : v.x < 0.0 ? (-1.0 - o.x) / v.x : 1e9;
  float sy = v.y > 0.0 ? (1.0 - o.y) / v.y : v.y < 0.0 ? (-1.0 - o.y) / v.y : 1e9;
  float sz = 1.0 / v.z;
  float sh = min(sz, min(sx, sy));
  vec3 p = o + v * sh;
  vec2 uv = vec2(0.5 + 0.5 * p.x, 0.5 - 0.5 * p.y) / (1.0 + SHOP_K * p.z) + 0.5 * (1.0 - 1.0 / (1.0 + SHOP_K * p.z));
  vec4 rc = textureLod(shopTex, vec3(uv, trade * 2.0), lod);
  vec3 c = rc.rgb;
  // the walls repainted per room: the room layer's alpha marks wall paint (255 none, 128 all; tools/shop-interiors trace.ts)
  float paint = clamp((1.0 - rc.a) * 2.0, 0.0, 1.0);
  if (paint > 0.0 && fract(rid * 53.7) > SHOP_PAINT_KEEP) {
    vec3 pal = 0.5 + 0.5 * cos(6.2832 * (fract(rid * 17.3) + vec3(0.0, 0.33, 0.67)));
    pal = mix(vec3(1.0), min(pal / max(dot(pal, vec3(0.299, 0.587, 0.114)), 0.45), vec3(1.6)), SHOP_PAINT_SAT * (0.4 + 0.6 * fract(rid * 5.1)));
    vec3 painted = dot(c, vec3(0.299, 0.587, 0.114)) * pal * (SHOP_PAINT_DARK + (1.0 - SHOP_PAINT_DARK) * fract(rid * 91.1));
    c = mix(c, painted, paint);
  }
  // the front cut-out, where the ray crosses its plane first
  float sm = SHOP_MID / v.z;
  vec3 pm = o + v * sm;
  float fy = (pm.y + 1.0) * 0.5 / SHOP_MID_H;
  if (sm < sh && abs(pm.x) < 1.0 && fy > 0.0 && fy < 1.0) {
    vec4 fr = textureLod(shopTex, vec3(0.5 + 0.5 * pm.x, 1.0 - fy, trade * 2.0 + 1.0), lod);
    c = mix(c, fr.rgb, fr.a);
  }
  // by day a random light level per room; after dark open, or a night light
  float home = step(shopHome0, trade);
  float open = step(rid, mix(SHOP_OPEN_NIGHT, SHOP_HOME_ON, home));
  float lit = mix(SHOP_LIT_MIN, SHOP_LIT_MAX, fract(rid * 7.7));
  c *= mix(lit, mix(SHOP_CLOSED, mix(SHOP_NIGHT, SHOP_HOME_NIGHT, home), open) * (0.9 + 0.2 * fract(rid * 7.7)), night);
  // a flat's sheers, at the glass: soft folds across, lit from outside by day and from the room after dark
  if (home > 0.5 && fract(rid * 31.3) < SHOP_HOME_SHEER) {
    float fold = 0.88 + 0.12 * sin(o.x * 14.0 + rid * 20.0);
    vec3 sheer = vec3(0.86, 0.84, 0.8) * fold * mix(1.0, mix(0.04, 0.55, open), night);
    c = mix(c, sheer, SHOP_HOME_SHEER_K);
  }
  return c;
}

// the wall's frame at this pixel: its outward normal flat (nh) and the way along it (t)
void shopFrame(vec3 n, out vec3 nh, out vec3 t) {
  nh = normalize(vec3(n.x, 0.0, n.z) + vec3(1e-5, 0.0, 0.0));
  t = vec3(-nh.z, 0.0, nh.x) * SHOP_MIRROR;
}
// An integer hash to 0..1: fract(sin(x)) loses its bits at world-sized arguments in float32 and repeats
float shopHash(float a, float b) {
  uvec2 q = uvec2(ivec2(int(a), int(b)));
  uint h = q.x * 1664525u + q.y * 22695477u + 1013904223u;
  h ^= h >> 16; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
  return float(h & 0xffffffu) / 16777216.0;
}

// a room needs a building at least this wide behind the glass (vRoomD - 1, the depth behind this wall; 0 = not known)
float shopFits(float need) { return vRoomD < 0.5 || vRoomD - 1.0 >= need ? 1.0 : 0.0; }
// how deep a room is drawn: the traced depth, squashed to fit a shallower building (less SHOP_BACK for its back wall)
float shopRoomD() { return vRoomD < 0.5 ? SHOP_ROOM_D : clamp(vRoomD - 1.0 - SHOP_BACK, 0.5 * SHOP_ROOM_D, SHOP_ROOM_D); }
float shopFade() { return (1.0 - smoothstep(SHOP_IM_FAR * 0.75, SHOP_IM_FAR, vDepth)) * shopFits(SHOP_MIN_D); }
float shopLod() { return clamp(log2(max(vDepth * SHOP_LOD_K, 1e-3)), 0.0, 8.0); }

// The room behind a shop window at this pixel: rgb, and in w how much of it to use (0 past SHOP_IM_FAR).
vec4 shopInterior(vec3 view, vec3 n, float footH, vec3 pc) {
  float k = shopFade();
  if (k <= 0.0) return vec4(0.0);
  vec3 nh, t;
  shopFrame(n, nh, t);
  // which shop: decided at the pane's centre (pc), so a shop boundary never splits a pane; where in the room: this pixel
  float s = dot(vWorld.xz, t.xz), sc = dot(pc.xz, t.xz);
  float wallId = floor(dot(pc.xz, nh.xz) + 0.5);
  // a signed shop by this window?
  float trade = -1.0, centre = 0.0, width = SHOP_SEG;
  for (int i = 0; i < ${SHOP_N}; i++) {
    vec4 f = shopFronts[i];
    if (f.z < 0.0) continue;
    vec2 d = pc.xz - f.xy;
    float off = abs(dot(d, nh.xz)), along = dot(d, t.xz);
    float hw = clamp(f.w, SHOP_W_MIN * 0.5, SHOP_W_MAX * 0.5);
    if (off < 1.6 && abs(along) < hw) { trade = f.z; centre = dot(f.xy, t.xz); width = 2.0 * hw; }
  }
  if (trade < 0.0) {
    float seg = floor(sc / SHOP_SEG);
    centre = (seg + 0.5) * SHOP_SEG;
    float r = shopHash(seg, wallId);
    trade = 0.0;
    for (int i = 0; i < 24; i++) { if (float(i) < shopTradeN - 1.0 && r > shopMix[i]) trade = float(i + 1); }
  }
  float rid = shopHash(floor(centre * 4.0) + trade * 7919.0, wallId * 31.0 + 17.0);
  vec3 o = vec3(clamp((s - centre) / (width * 0.5), -0.99, 0.99), clamp(footH / SHOP_ROOM_H * 2.0 - 1.0, -0.99, 0.99), 0.0);
  vec3 v = vec3(dot(view, t) / (width * 0.5), view.y / (SHOP_ROOM_H * 0.5), max(dot(view, -nh), 0.02) / shopRoomD());
  return vec4(shopRoomRay(o, v, trade, rid, shopLod()), k);
}

// The hall behind a tall glazed ground storey: one per SHOP_HALL_W of wall, a lobby or a mall by its hash.
vec4 shopHall(vec3 view, vec3 n, float footH, vec3 pc) {
  float k = shopFade();
  if (k <= 0.0 || shopHall0 < 0.0 || shopFits(SHOP_HALL_MIN_D) < 0.5) return vec4(0.0);
  vec3 nh, t;
  shopFrame(n, nh, t);
  float s = dot(vWorld.xz, t.xz), sc = dot(pc.xz, t.xz);
  float wallId = floor(dot(pc.xz, nh.xz) + 0.5);
  float seg = floor(sc / SHOP_HALL_W);
  float centre = (seg + 0.5) * SHOP_HALL_W;
  float r = shopHash(seg, wallId);
  float trade = shopHall0 + step(0.5, r);
  float rid = fract(r * 7.13 + 0.21);
  vec3 o = vec3(clamp((s - centre) / (SHOP_HALL_W * 0.5), -0.99, 0.99), clamp(footH / SHOP_HALL_H * 2.0 - 1.0, -0.99, 0.99), 0.0);
  vec3 v = vec3(dot(view, t) / (SHOP_HALL_W * 0.5), view.y / (SHOP_HALL_H * 0.5), max(dot(view, -nh), 0.02) / SHOP_HALL_D);
  return vec4(shopRoomRay(o, v, trade, rid, shopLod()), k);
}

// An upper-storey window that is a flat's (SHOP_UPPER of them, by its seed winR; office: SHOP_UPPER_OFFICE of the office panes): the room behind it, its floor SHOP_SILL under the
// pane's foot, the pane looking into the middle SHOP_UPPER_W of the room. up: 0..1 up the pane, paneM its height (m; worked
// out by the caller, outside any branch, from the derivatives). w = 0 for the rest.
vec4 shopUpper(vec3 view, vec3 n, vec3 pc, float up, float paneM, float winR, bool office) {
  if (fract(winR * 61.7) > (office ? SHOP_UPPER_OFFICE : SHOP_UPPER) || (office ? shopOffice < 0.0 : shopHome0 >= shopTradeN)) return vec4(0.0);
  float k = shopFade();
  if (k <= 0.0) return vec4(0.0);
  vec3 nh, t;
  shopFrame(n, nh, t);
  paneM = clamp(paneM, 0.6, 3.0);
  float trade = office ? shopOffice : shopHome0 + min(floor(fract(winR * 17.9) * 3.0), shopTradeN - shopHome0 - 1.0);
  float rid = fract(winR * 7.31 + 0.37);
  float hw = SHOP_UPPER_W * 0.5;
  vec3 o = vec3(clamp((dot(vWorld.xz, t.xz) - dot(pc.xz, t.xz)) / hw, -0.99, 0.99), clamp((SHOP_SILL + up * paneM) / SHOP_ROOM_H * 2.0 - 1.0, -0.99, 0.99), 0.0);
  vec3 v = vec3(dot(view, t) / hw, view.y / (SHOP_ROOM_H * 0.5), max(dot(view, -nh), 0.02) / shopRoomD());
  return vec4(shopRoomRay(o, v, trade, rid, shopLod()), k);
}
`

export function shopRegionOf(roadPaint?: string): ShopRegion { return roadPaint === 'paris' ? 'paris' : 'sf' }

let REGION: ShopRegion = 'paris'
let TEX: RawTexture2DArray | null = null
let loading = false
const waiting: ShaderMaterial[] = []
export function setShopRegion(r: ShopRegion): void { REGION = r }

interface Front { x: number; z: number; trade: number; hw: number; nx: number; nz: number }
const fronts = new Map<string, Front[]>()

/** a signed shop (signs.ts), by its tile; trade read from its name; halfWidth metres along its wall */
export function registerShopFront(tile: string, x: number, z: number, name: string, halfWidth: number, nx = 0, nz = 0, tag = ''): void {
  // a sign no trade matches (a hairdresser, a hardware shop) shows the plain boutique, not a random room
  const trade = Math.max(0, tradeOf(REGION, name, tag))
  let l = fronts.get(tile)
  if (!l) fronts.set(tile, (l = []))
  l.push({ x, z, trade, hw: halfWidth, nx, nz })
}
export function dropShopFronts(tile: string): void { fronts.delete(tile) }

/** the sheet → one layer per cell, for the shader's texture array; materials wait for it */
function load(scene: Scene, assetBase: string): void {
  if (loading) return
  loading = true
  const fallback = (why: string): void => { console.warn(`shop interiors: ${why}; plain rooms`) }
  const n = TRADES[REGION].length * 2
  const px = LAYER_PX
  const t: Texture = new Texture(`${assetBase.replace(/facades\/?$/, '')}shop-interiors/${REGION}.webp`, scene, true, false, Texture.NEAREST_SAMPLINGMODE, () => {
    const size = t.getSize()
    const cols = SHEET_COLS
    const cell = size.width / cols
    t.readPixels()?.then((pix) => {
      const src = new Uint8Array(pix.buffer, pix.byteOffset, pix.byteLength)
      const data = new Uint8Array(px * px * 4 * n)
      for (let i = 0; i < n; i++) {
        const { col, row } = cellOf(i >> 1, (i & 1) === 1)
        for (let y = 0; y < px; y++) {
          const sy = Math.floor(y * cell / px) + row * cell
          for (let x = 0; x < px; x++) {
            const sx = Math.floor(x * cell / px) + col * cell
            const so = (sy * size.width + sx) * 4, d = ((i * px + y) * px + x) * 4
            data[d] = src[so]; data[d + 1] = src[so + 1]; data[d + 2] = src[so + 2]; data[d + 3] = src[so + 3]
          }
        }
      }
      if (TEX || scene.isDisposed) return
      TEX = new RawTexture2DArray(data, px, px, n, Constants.TEXTUREFORMAT_RGBA, scene, true, false, Texture.TRILINEAR_SAMPLINGMODE)
      TEX.wrapU = Texture.CLAMP_ADDRESSMODE
      TEX.wrapV = Texture.CLAMP_ADDRESSMODE
      for (const m of waiting) m.setTexture('shopTex', TEX)
      t.dispose()
    }).catch((e) => fallback(`no sheet (${String(e)})`))
  }, () => fallback('sheet failed to load'))
}

let PLACEHOLDER: RawTexture2DArray | null = null
function placeholder(scene: Scene): RawTexture2DArray {
  if (PLACEHOLDER) return PLACEHOLDER
  const n = TRADES[REGION].length * 2
  const d = new Uint8Array(4 * n)
  for (let i = 0; i < n; i++) d.set(i % 2 ? [0, 0, 0, 0] : [150, 128, 100, 255], i * 4)
  return (PLACEHOLDER = new RawTexture2DArray(d, 1, 1, n, Constants.TEXTUREFORMAT_RGBA, scene, false, false, Texture.NEAREST_SAMPLINGMODE))
}

const EMPTY: number[] = new Array<number>(SHOP_N * 4).fill(0).map((_, i) => (i % 4 === 2 ? -1 : 0))

/** a facade material that draws shop interiors: its sampler, odds, and an empty list; not ready until the sheet is */
export function bindShopInteriors(mat: ShaderMaterial, scene: Scene, assetBase: string): void {
  load(scene, assetBase)
  const mix = TRADE_MIX[REGION]
  const sum = mix.reduce((a, b) => a + b, 0)
  let acc = 0
  const cum = Array.from({ length: 24 }, (_, i) => (i < mix.length ? (acc += mix[i]) / sum : 1))
  mat.setFloats('shopMix', cum)
  mat.setFloat('shopTradeN', mix.length)
  mat.setFloat('shopHome0', HOME0[REGION] < 0 ? 99 : HOME0[REGION])
  mat.setFloat('shopOffice', OFFICE[REGION])
  mat.setFloat('shopHall0', HALL[REGION])
  mat.setArray4('shopFronts', EMPTY)
  waiting.push(mat)
  // until the sheet arrives, a 1×1 warm room per layer, so near buildings never wait on it
  mat.setTexture('shopTex', TEX ?? placeholder(scene))
}

/** each frame: the nearest signed shops to the eye, to every material that draws interiors */
let lastX = Infinity, lastZ = Infinity
export function updateShopFronts(eye: Vector3): void {
  if (!waiting.length) return
  if (Math.hypot(eye.x - lastX, eye.z - lastZ) < 2) return
  lastX = eye.x; lastZ = eye.z
  const near: { f: Front; d: number }[] = []
  for (const l of fronts.values()) for (const f of l) {
    const d = Math.hypot(f.x - eye.x, f.z - eye.z)
    if (d < SHOP_LIST_R) near.push({ f, d })
  }
  near.sort((a, b) => a.d - b.d)
  const arr = EMPTY.slice()
  near.slice(0, SHOP_N).forEach(({ f }, i) => { arr[i * 4] = f.x; arr[i * 4 + 1] = f.z; arr[i * 4 + 2] = f.trade; arr[i * 4 + 3] = f.hw })
  for (const m of waiting) m.setArray4('shopFronts', arr)
}
/** force the next update (a tile came or went) */
export function shopFrontsChanged(): void { lastX = Infinity }

/** for tools that photograph a shop: the registered fronts, nearest the point first */
;(globalThis as unknown as { __shopFronts?: (x: number, z: number) => unknown }).__shopFronts = (x: number, z: number) =>
  [...fronts.values()].flat().map((f) => ({ ...f, trade: TRADES[REGION][f.trade], d: Math.round(Math.hypot(f.x - x, f.z - z)) })).sort((a, b) => a.d - b.d).slice(0, 12)
