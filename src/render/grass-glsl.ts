/**
 * GRASS (owner, 2026-11-26: "grass that looks GREAT, fast"; docs/GRASS-PLAN.md phase 1). Ground-shader arithmetic only: no
 * texture, no geometry. One GLSL chunk is shared by the two shaders that draw grass, so a lawn meets the base ground without a seam:
 *   - the base ground (render/road-material.ts, surface 'grass', define GRASS_GROUND): type 3, unkempt
 *   - the park, grass and pitch polygons and the garden lawns (render/facade-material.ts, 'ground' variant, define GRASS_AREAS): the
 *     type is carried in the vertex colour alpha's fraction (GRASS_CODE_*), set where the areas mesh is built (render/city.ts)
 *
 * Types (how far each runs to patchy: GR.upkeep): 1 manicured (gardens, pitches: flawless, mowing stripes), 2 park lawn (well trimmed), 3 unkempt (dry patches, worn bare ground, tufts, weeds),
 * 4 meadow (straw and gold, scrub clumps, sparse flowers).
 *
 * A compile-time GRASS_DETAIL, like ROAD_DETAIL and FACADE_DETAIL: 0 off (today's flat green, to the instruction), 1 simple
 * (macro noise, dry patches, stripes, grazing-angle shift, sheen), 2 full (patch and fine scales, tufts, wear, near flecks, a second
 * rotated sample of the road page).
 *
 * Real lawns (Commons photos, docs/GRASS-PLAN.md) are olive, #8E9238 to #94A165, with a 2 to 3.7x bright/dark spread, not saturated green.
 * Colours here are albedo, before light: the shaders light them as they light everything else (about x1.25 in full sun).
 */
export const GR = {
  /** albedo colours: lawn green, dry straw, meadow's scrub green and gold, dark tufts and shade, bare worn soil */
  green: [0.22, 0.26, 0.12] as [number, number, number],
  straw: [0.40, 0.34, 0.19] as [number, number, number],
  scrub: [0.30, 0.32, 0.13] as [number, number, number],
  gold: [0.47, 0.41, 0.25] as [number, number, number],
  dusty: [0.28, 0.29, 0.17] as [number, number, number],
  dark: [0.14, 0.19, 0.06] as [number, number, number],
  bare: [0.34, 0.28, 0.19] as [number, number, number],
  /**
   * UPKEEP, per type [manicured, lawn, unkempt, meadow] (owner, 2026-11-26: "in smaller parks the grass is typically well-trimmed,
   * and in gardens it is perfectly maintained and nearly flawless"; the patchy green and yellow is for big unkempt ground only):
   *   dry: how dry it runs (0 none, 1 all straw; the dry patches start at noise 0.8 minus this x 0.8)
   *   dusty: how far the dusty olive patches go
   *   macro: share of the 57 m brightness swing (lum1)
   *   calm: share of the 2–20 m swings (lum2, lumPatch, lumMid): mottling there reads as tree shade on open lawn
   *   wear: worn bare ground odds
   *   fleck: clover, weed and flower odds a cell
   *   tuft: darker tufts and scrub clumps
   */
  upkeep: {
    dry: [0, 0, 0.32, 0.50],
    dusty: [0, 0.22, 0.7, 0.7],
    macro: [0.25, 0.55, 1, 1],
    calm: [0.12, 0.28, 1, 1],
    wear: [0, 0.04, 1.0, 0.2],
    fleck: [0, 0.004, 0.07, 0.045],
    tuft: [0, 0, 1, 1],
  } as Record<string, [number, number, number, number]>,
  /** noise scales (m): the dry and green macro patches, the second macro, the patches, a tuft, a meadow's scrub clump, a worn patch */
  macro1: 57, macro2: 19, patch: 5.5, mid: 1.8, tuft: 2.4, clump: 4.2, wear: 7, fine: 0.7, grain: 0.22, blade: 0.07,
  /** brightness swing (peak to peak, fraction) at each scale: macro1, macro2, patch, fine grain, and the page's own grain */
  lum1: 0.40, lum2: 0.34, lumPatch: 0.42, lumMid: 0.34, lumFine: 0.40, lumPage: 1.2, lumGrain: 0.45, lumBlade: 0.35,
  /** darker tufts (how much of dark they mix to), worn bare ground (share of its type below, bare mixes to this much) */
  tuftAmt: 0.55, wearAmt: 0.85,
  /** mowing stripes on manicured: the band width (m), the world direction (unit), brightness swing */
  // (0.24 swung the bands a quarter either way, bold diagonals across every garden lawn that the aerials do not show — the Carrousel's
  //  and the Tuileries' read as one even green from above; owner, 2026-11-28: a hint of them, close up)
  stripeW: 3.2, stripeDir: [0.8, 0.6] as [number, number], stripeAmp: 0.08,
  /** flecks (clover, weed, flowers): cells per metre, the depth (m) they are gone by (odds: upkeep.fleck) */
  fleckDens: 5, fleckNear: 24,
  /** grazing angle (blade sides, not soil): the yellow shift, the saturation gain, the brightening far off (depth m from, to) */
  grazeYellow: 0.08, grazeSat: 0.12, grazeLum: 0.05, grazeFrom: 12, grazeTo: 160,
  /** backlit sheen: the strength, when looking toward the sun */
  sheen: 0.20,
  /** the pixel footprint (m) the fine terms are gone by: from, to */
  fadeFrom: 0.10, fadeTo: 0.55,
  /** area types decided at city build time (render/city.ts): a mapped `grass` polygon over this many m2 is meadow, a `park` over PARK_BIG m2 is unkempt */
  meadowArea: 30000, parkBigArea: 400000,
}

/**
 * STYLES (owner, 2026-12-11: "can we try some other grass shaders? this is a weak spot", then of the trials: "all of them. we
 * should use different ones in different places"). Each grass type has its own, `GS.byType`; `?grassstyle=N` forces one
 * everywhere (0: the look before, its darker palette too). The old lit lawn measured #3C4710 in the Champ de Mars shots against
 * the photos' #8E9238, so every style lifts the palette by `bright` (GR's colours, so the near-field cards follow).
 *   1 photo: the base shader alone
 *   2 clumps: Voronoi clumps of blades, each lit by its own leaning normal against the sun, dark gaps between them
 *   3 fur: blades seen edge-on, noise stretched along the line of sight, so the near ground reads as standing grass
 *   4 painterly: warm/cool hue by the light, brush-stroke cells, a softly posterised value, like the trees
 *   5 long grass (owner: "a long grass simulated style for marin or certain prairie-like areas"): blades lying combed along a
 *     wandering flow, wind gusts rolling across as pale waves (the one moving term: `grassTime`), strands, seed heads far off
 */
const styleAsked = typeof location !== 'undefined' ? new URLSearchParams(location.search).get('grassstyle') : null
/** -1: each type its own (GS.byType); otherwise the one style forced */
export const GRASS_STYLE: number = styleAsked === null ? -1 : Number(styleAsked) || 0
export const GS = {
  /** the style per type [manicured, lawn, unkempt, meadow]: gardens and pitches painterly, park lawns clumps, verges and meadows fur */
  byType: [4, 2, 3, 5],
  /** the palette lift per colour (every style but 0): the greens were the dark ones; straw and gold were already light (Marin blew out at 1.7) */
  bright: { green: 1.7, scrub: 1.45, dusty: 1.6, dark: 1.6, straw: 1.15, gold: 1.05, bare: 1.25 } as Record<string, number>,
  /** clumps (2): cell size (m) per type [manicured, lawn, unkempt, meadow], dome tilt, random lean, gap darkness, strength, blade size (m) */
  clump: [0.07, 0.09, 0.14, 0.22], dome: 0.6, lean: 0.3, cav: 0.22, clumpAmt: 0.55, blade: 0.05, bladeAmp: 0.30,
  /** fur (3): finest blade width (m), the next octaves' step, length along the view (x width), brightness swing, tip warmth */
  furW: 0.012, furStep: 3.2, furLen: 9, furAmp: 0.75, furTip: 0.12,
  /** painterly (4): the cool and warm tints, how fast lum swings between them, stroke size (m) and stretch, stroke jitter, value bands, posterise share */
  cool: [0.82, 1.0, 1.25] as [number, number, number], warm: [1.18, 1.06, 0.70] as [number, number, number], hueGain: 1.6,
  stroke: 0.55, strokeStretch: 2.6, strokeJit: 0.10, bands: 5, post: 0.25,
  /** painterly's colour: saturation gain and darkening on the lifted palette (more saturated, like the trees') */
  paintSat: 1.8, paintMul: 0.8,
  /**
   * long grass (5): the wind's direction (radians, world x toward z), the flow's turn (radians) and scale (m); gusts: scale (m),
   * speed (m/s), brightness swing, how pale the bowed blades go and the undersides' tint; the comb's sheen looking along it;
   * strands: width (m), length (x width), swing; seed heads: colour, share at grazing angles
   */
  windAng: 0.6, flowTurn: 1.4, flowScale: 9,
  gustScale: 16, gustSpeed: 3.2, gustAmp: 0.22, gustPale: 0.28, under: [1.22, 1.16, 0.96] as [number, number, number],
  combAmp: 0.16, strandW: 0.02, strandLen: 10, strandAmp: 0.35,
  seed: [0.50, 0.44, 0.30] as [number, number, number], seedAmt: 0.20,
}
/** the grass chunk's own uniforms: a host lists them and calls bindGrass (only the wind's clock today) */
export const GRASS_UNIFORMS = ['grassTime']
export function bindGrass(mat: { onBindObservable: { add(f: () => void): unknown }; getEffect(): { setFloat(n: string, v: number): unknown } | null }): void {
  // (wrapped hourly: a float clock loses its fraction after days, and the game runs indefinitely)
  mat.onBindObservable.add(() => mat.getEffect()?.setFloat('grassTime', (performance.now() / 1000) % 3600))
}
if (GRASS_STYLE !== 0) {
  for (const n of ['green', 'straw', 'scrub', 'gold', 'dusty', 'dark', 'bare'] as const) GR[n] = GR[n].map((v) => Math.min(1, v * GS.bright[n])) as [number, number, number]
}

export const GRASS_TYPE = { manicured: 1, lawn: 2, unkempt: 3, meadow: 4 }
/** the type rides in the colour alpha's fraction (a glass tint's code is below 0.5, buildings.ts glassCode / 8192 x 4096) */
export const GRASS_CODE_BASE = 0.5, GRASS_CODE_STEP = 0.05
export const grassCode = (type: number): number => GRASS_CODE_BASE + GRASS_CODE_STEP * type

let GRASS_DETAIL = 2
/** before anything is built (game.ts): materials read it as they are made */
export function setGrassDetail(level: number): void { GRASS_DETAIL = level }
export function getGrassDetail(): number { return GRASS_DETAIL }

const f = (v: number): string => v.toFixed(4)
const v3 = (c: readonly number[]): string => `vec3(${c.map(f).join(', ')})`
/** a per-type upkeep value (GR.upkeep) for the GLSL's type t */
const up = (k: string): string => `gPick(vec4(${GR.upkeep[k].map(f).join(', ')}), t)`
const PICK = 'float gPick(vec4 v, float t) { return t < 1.5 ? v.x : t < 2.5 ? v.y : t < 3.5 ? v.z : v.w; }'

/**
 * The shared chunk. Needs `GRASS_DETAIL` defined and, in the host, a call `grassSurface(...)` made in uniform flow (it takes
 * derivatives through `fw`, which the host computes outside any branch). Returns the albedo; `sheen` is the share of sunlit
 * brightness to add (host: lit += base * sunColour * sheen).
 */
export const GRASS_GLSL = `
#define GRASS_STYLE ${GRASS_STYLE}
uniform float grassTime;
float gHash(vec2 p) {
  p = mod(p, 997.0);
  vec3 q = fract(vec3(p.xyx) * 0.1031);
  q += dot(q, q.yzx + 33.33);
  return fract((q.x + q.y) * q.z);
}
float gNoise(vec2 p) {
  vec2 i = floor(p);
  vec2 f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(gHash(i), gHash(i + vec2(1.0, 0.0)), f.x), mix(gHash(i + vec2(0.0, 1.0)), gHash(i + vec2(1.0, 1.0)), f.x), f.y);
}
${PICK}
// nearest cell of a jittered grid: returns the distance to its point; dv points from here to it, h its hash, edge d2 - d1
float gVor(vec2 x, out vec2 dv, out float h, out float edge) {
  vec2 n = floor(x), f = fract(x);
  float d1 = 8.0, d2 = 8.0;
  dv = vec2(0.0); h = 0.0;
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
    vec2 g = vec2(float(i), float(j));
    vec2 r = g + vec2(gHash(n + g), gHash(n + g + 17.3)) - f;
    float d = dot(r, r);
    if (d < d1) { d2 = d1; d1 = d; dv = r; h = gHash(n + g + 5.1); } else if (d < d2) d2 = d;
  }
  edge = sqrt(d2) - sqrt(d1);
  return sqrt(d1);
}

/*
 * t: 1 manicured, 2 lawn, 3 unkempt, 4 meadow. wp: the world position. depth: view depth (m). view: unit, eye to point.
 * fw: the pixel's footprint on the ground (m). grain: the page's own luminance deviation, already scaled by the host.
 */
vec3 grassSurface(float t, vec3 wp, float depth, vec3 view, vec3 sunDir, float fw, float grain, out float sheen) {
  vec2 p = wp.xz;
  float amt = ${up('dry')};
  float m1 = gNoise(p / ${f(GR.macro1)});
  float m2 = gNoise(p / ${f(GR.macro2)} + 7.3);
  float mm = m1 * 0.6 + m2 * 0.4;
  float dry = smoothstep(0.80 - amt * 0.8, 1.0 - amt * 0.8, mm) * step(0.001, amt);
  vec3 greenC = t > 3.5 ? ${v3(GR.scrub)} : ${v3(GR.green)};
  vec3 dryC = t > 3.5 ? ${v3(GR.gold)} : ${v3(GR.straw)};
  // dusty olive patches: a lawn is rarely the green of a leaf
  greenC = mix(greenC, ${v3(GR.dusty)}, smoothstep(0.45, 0.8, m2) * ${up('dusty')});
  vec3 c = mix(greenC, dryC, dry);
  float calm = ${up('calm')};
  float lum = (1.0 + (m1 - 0.5) * ${f(GR.lum1)} * ${up('macro')}) * (1.0 + (m2 - 0.5) * ${f(GR.lum2)} * calm);
  float fine = 1.0 - smoothstep(${f(GR.fadeFrom)}, ${f(GR.fadeTo)}, fw);
  float wear = 0.0;
#if GRASS_DETAIL > 1
  float m3 = gNoise(p / ${f(GR.patch)} + 13.1);
  lum *= 1.0 + (m3 - 0.5) * ${f(GR.lumPatch)} * calm;
  lum *= 1.0 + (gNoise(p / ${f(GR.mid)} + 29.3) - 0.5) * ${f(GR.lumMid)} * calm * (1.0 - smoothstep(0.2, 0.9, fw));
  lum *= 1.0 + (gNoise(p / ${f(GR.fine)} + 3.1) - 0.5) * ${f(GR.lumFine)} * fine + grain * ${f(GR.lumPage)} * fine;
  // grain and blade scales: only the rider's own feet see them (the pixel is far under a blade there), so they go first as fw grows
  float nearG = 1.0 - smoothstep(0.012, 0.09, fw);
  lum *= 1.0 + (gNoise(p / ${f(GR.grain)} + 51.7) - 0.5) * ${f(GR.lumGrain)} * nearG;
  float nearB = 1.0 - smoothstep(0.004, 0.03, fw);
  lum *= 1.0 + (gNoise(vec2(p.x * 2.6, p.y) / ${f(GR.blade)} + 77.3) - 0.5) * ${f(GR.lumBlade)} * nearB;
  // darker tufts: small ones on unkempt ground, wider scrub clumps on a meadow
  float tuftS = t > 3.5 ? ${f(GR.clump)} : ${f(GR.tuft)};
  float tuft = smoothstep(0.62, 0.86, gNoise(p / tuftS + 4.7)) * ${up('tuft')};
  c = mix(c, ${v3(GR.dark)}, tuft * ${f(GR.tuftAmt)} * (1.0 - 0.45 * dry));
  // worn bare ground
  float wearOdds = ${up('wear')};
  wear = smoothstep(0.72, 0.9, gNoise(p / ${f(GR.wear)} + 21.7) * 0.7 + m3 * 0.3) * wearOdds;
#endif
  // mowing stripes: bands in world space, lost to a pixel wider than them
  if (t < 1.5) {
    float sx = dot(p, vec2(${f(GR.stripeDir[0])}, ${f(GR.stripeDir[1])})) / ${f(GR.stripeW)};
    float fx = fw / ${f(GR.stripeW)};
    float tri = abs(fract(sx) - 0.5) * 2.0;
    float band = smoothstep(0.5 - fx - 0.06, 0.5 + fx + 0.06, tri) * 2.0 - 1.0;
    // blades bent one way and the other catch the light differently: the bands read stronger looking along them than across
    float al = abs(dot(normalize(view.xz + 1e-4), vec2(-${f(GR.stripeDir[1])}, ${f(GR.stripeDir[0])})));
    lum *= 1.0 + band * ${f(GR.stripeAmp)} * (0.65 + 0.5 * al) * (1.0 - smoothstep(0.1, 0.4, fx));
    c = mix(c, c * vec3(1.03, 1.0, 0.93), band * 0.5 + 0.5);
  }
  // the grazing angle: a rider sees blade sides, so yellower, more saturated, a little brighter toward the horizon, less soil
  float gz = smoothstep(0.55, 0.95, 1.0 - clamp(-view.y, 0.0, 1.0));
  c *= mix(vec3(1.0), vec3(1.08, 1.04, 0.80), gz * ${f(GR.grazeYellow)});
  float l = dot(c, vec3(0.333));
  c = mix(vec3(l), c, 1.0 + gz * ${f(GR.grazeSat)});
  lum *= 1.0 + gz * ${f(GR.grazeLum)} * smoothstep(${f(GR.grazeFrom)}, ${f(GR.grazeTo)}, depth);
#if GRASS_STYLE < 0
  float gst = gPick(vec4(${GS.byType.map(f).join(', ')}), t);
#else
  float gst = float(GRASS_STYLE);
#endif
#if GRASS_DETAIL > 1
  if (gst > 1.5 && gst < 2.5) {
    // CLUMPS: each clump's blades lean out from its middle and one random way; lit against the sun, dark in the gaps
    float cs = gPick(vec4(${GS.clump.map(f).join(', ')}), t);
    vec2 dv; float h; float edge;
    gVor(p / cs, dv, h, edge);
    float fade = 1.0 - smoothstep(cs * 0.12, cs * 0.7, fw);
    float a = h * 6.2832;
    vec2 tilt = -dv * ${f(GS.dome)} + vec2(cos(a), sin(a)) * ${f(GS.lean)};
    vec3 n = normalize(vec3(tilt.x, 1.0, tilt.y));
    vec3 L = -normalize(sunDir);
    float ratio = clamp(dot(n, L), 0.0, 1.6) / max(L.y, 0.25);
    float cav = mix(1.0 - ${f(GS.cav)}, 1.0, smoothstep(0.0, 0.3, edge));
    lum *= mix(1.0, ratio * cav * (0.9 + 0.2 * h), fade * ${f(GS.clumpAmt)});
    c *= mix(vec3(1.0), vec3(1.06, 1.03, 0.84), clamp(ratio - 1.0, 0.0, 1.0) * fade);
    // single blades inside the clump, only at the rider's feet
    float bl = gHash(floor(vec2(p.x * 2.2, p.y) / ${f(GS.blade)}) + h * 31.0);
    lum *= 1.0 + (bl - 0.5) * ${f(GS.bladeAmp)} * (1.0 - smoothstep(${f(GS.blade * 0.25)}, ${f(GS.blade * 0.9)}, fw));
  }
  if (gst > 2.5 && gst < 3.5) {
    // FUR: blades stand up, so along the line of sight they read as streaks; three octaves, each gone once a pixel is wider
    // (polar about the eye: across is arc length, along is range. Two angle origins half a turn apart, each weighted to nothing
    //  at its own seam)
    vec2 pe = p - eye.xz;
    float r = length(pe) + 1e-3;
    float a1 = atan(pe.y, pe.x), a2 = atan(-pe.y, -pe.x);
    float w1 = cos(a1 * 0.5); w1 *= w1;
    float s = 0.0, w = ${f(GS.furW)};
    for (int k = 0; k < 3; k++) {
      float fk = 1.0 - smoothstep(w * 0.3, w * 1.3, fw);
      vec2 sc = vec2(1.0 / w, 1.0 / (w * ${f(GS.furLen)}));
      float o = 11.0 * float(k);
      s += (mix(gNoise(vec2(a2 * r, r) * sc + o), gNoise(vec2(a1 * r, r) * sc + o), w1) - 0.5) * fk;
      w *= ${f(GS.furStep)};
    }
    lum *= 1.0 + s * ${f(GS.furAmp)} * (0.35 + 0.65 * gz);
    // the tips catch the light: paler and warmer toward the horizon
    c = mix(c, c * vec3(1.10, 1.08, 0.88), ${f(GS.furTip)} * gz * 2.0);
  }
#endif
  if (gst > 4.5) {
    // LONG GRASS: blades lying combed along a wandering flow; gusts roll downwind, bowing them so the paler undersides show
    vec2 wd = vec2(${f(Math.cos(GS.windAng))}, ${f(Math.sin(GS.windAng))});
    float fa = (gNoise(p / ${f(GS.flowScale)} + 61.0) - 0.5) * ${f(GS.flowTurn)};
    vec2 d = vec2(wd.x * cos(fa) - wd.y * sin(fa), wd.x * sin(fa) + wd.y * cos(fa));
    vec2 gp = p - wd * grassTime * ${f(GS.gustSpeed)};
    float g = gNoise(gp / ${f(GS.gustScale)} + 3.7) * 0.65 + gNoise(gp / ${f(GS.gustScale * 0.37)} + 8.1) * 0.35;
    float gust = smoothstep(0.45, 0.85, g);
    vec2 dd = normalize(mix(d, wd, gust * 0.8));
    // the comb shines looking along it, darker looking against (as mowing stripes do)
    lum *= 1.0 + dot(normalize(view.xz + 1e-5), dd) * ${f(GS.combAmp)} * (0.4 + 0.6 * gz);
    lum *= 1.0 + (gust - 0.3) * ${f(GS.gustAmp)};
    c = mix(c, c * ${v3(GS.under)}, gust * ${f(GS.gustPale)});
#if GRASS_DETAIL > 1
    // strands along the wind, bent by a warp rather than a rotation (a rotation of world coordinates swims at any distance)
    vec2 q = vec2(dot(p, vec2(-wd.y, wd.x)), dot(p, wd));
    q.x += (gNoise(p / ${f(GS.flowScale * 0.4)} + 17.0) - 0.5) * ${f(GS.flowScale * 0.25)};
    float s = 0.0, w = ${f(GS.strandW)};
    for (int k = 0; k < 3; k++) {
      float fk = 1.0 - smoothstep(w * 0.3, w * 1.3, fw);
      s += (gNoise(vec2(q.x / w, q.y / (w * ${f(GS.strandLen)})) + 23.0 * float(k)) - 0.5) * fk;
      w *= ${f(GS.furStep)};
    }
    lum *= 1.0 + s * ${f(GS.strandAmp)};
#endif
    // seed heads: the tops, which is all a low eye sees far off
    c = mix(c, ${v3(GS.seed)}, gz * ${f(GS.seedAmt)} * smoothstep(5.0, 40.0, depth));
  }
  if (gst > 3.5 && gst < 4.5) {
    // PAINTERLY: saturated like the trees, and hue, not value, carries the light: warm yellow-green where bright, cool blue-green where low
    c = mix(vec3(dot(c, vec3(0.333))), c, ${f(GS.paintSat)}) * ${f(GS.paintMul)};
    float hk = clamp((lum - 1.0) * ${f(GS.hueGain)} + 0.5, 0.0, 1.0);
    c *= mix(${v3(GS.cool)}, ${v3(GS.warm)}, hk);
#if GRASS_DETAIL > 1
    // brush strokes: stretched cells, each a little warmer or cooler, gone into the mean far off
    vec2 sp = vec2(p.x * 0.8 + p.y * 0.6, p.y * 0.8 - p.x * 0.6) * vec2(1.0, ${f(GS.strokeStretch)}) / ${f(GS.stroke)};
    vec2 dv; float h; float edge;
    gVor(sp, dv, h, edge);
    float sf = 1.0 - smoothstep(${f(GS.stroke * 0.15)}, ${f(GS.stroke * 0.8)}, fw);
    c *= mix(vec3(1.0), mix(${v3(GS.cool)}, ${v3(GS.warm)}, h), ${f(GS.strokeJit)} * sf);
    lum *= 1.0 + (h - 0.5) * ${f(GS.strokeJit)} * sf;
#endif
    // a softly posterised value: painted, not photographed
    float lq = floor(lum * ${f(GS.bands)} + 0.5) / ${f(GS.bands)};
    lum = mix(lum, lq, ${f(GS.post)});
  }
  c = mix(c, ${v3(GR.bare)}, wear * ${f(GR.wearAmt)} * (1.0 - 0.7 * gz));
  c *= lum;
#if GRASS_DETAIL > 1
  // clover, weeds and flowers, near only
  float nearF = 1.0 - smoothstep(${f(GR.fleckNear * 0.35)}, ${f(GR.fleckNear)}, depth);
  float odds = ${up('fleck')};
  if (nearF > 0.0 && odds > 0.0) {
    vec2 fp = p * ${f(GR.fleckDens)};
    vec2 cell = floor(fp);
    float h = gHash(cell);
    float h2 = gHash(cell + 41.7);
    vec2 off = vec2(gHash(cell + 3.3), gHash(cell + 9.1)) * 0.5 + 0.25;
    float spot = (1.0 - smoothstep(0.10, 0.20, length(fract(fp) - off))) * step(h, odds) * nearF;
    vec3 fc = t < 3.5
      ? (h2 < 0.55 ? vec3(0.34, 0.47, 0.15) : h2 < 0.8 ? vec3(0.80, 0.62, 0.07) : vec3(0.80, 0.78, 0.68))
      : (h2 < 0.4 ? vec3(0.82, 0.66, 0.08) : h2 < 0.7 ? vec3(0.80, 0.78, 0.70) : h2 < 0.88 ? vec3(0.55, 0.38, 0.62) : vec3(0.72, 0.12, 0.06));
    c = mix(c, fc, spot * 0.9);
  }
#endif
  // looking toward the sun the blades glow
  float back = pow(max(dot(view, -normalize(sunDir)), 0.0), 3.0);
  sheen = back * gz * ${f(GR.sheen)} * (1.0 - wear) * (0.5 + 0.5 * (1.0 - dry));
  return c;
}
`

/**
 * The same field for the near-field grass (render/grass-near.ts `fieldGlsl`): the ground's own macro colour, dry
 * patches and worn ground, so a blade grows out of the colour under it and the edge of the near ring cannot be seen.
 * No derivatives (it runs in a vertex shader too). Alpha is how tall the grass stands here, 0..1: low on worn ground.
 */
export const GRASS_FIELD_GLSL = `
float gHash(vec2 p) {
  p = mod(p, 997.0);
  vec3 q = fract(vec3(p.xyx) * 0.1031);
  q += dot(q, q.yzx + 33.33);
  return fract((q.x + q.y) * q.z);
}
float gNoise(vec2 p) {
  vec2 i = floor(p);
  vec2 f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(gHash(i), gHash(i + vec2(1.0, 0.0)), f.x), mix(gHash(i + vec2(0.0, 1.0)), gHash(i + vec2(1.0, 1.0)), f.x), f.y);
}
${PICK}
vec4 grassField(vec2 p, float t) {
  float amt = ${up('dry')};
  float m1 = gNoise(p / ${f(GR.macro1)});
  float m2 = gNoise(p / ${f(GR.macro2)} + 7.3);
  float mm = m1 * 0.6 + m2 * 0.4;
  float dry = smoothstep(0.80 - amt * 0.8, 1.0 - amt * 0.8, mm) * step(0.001, amt);
  vec3 greenC = t > 3.5 ? ${v3(GR.scrub)} : ${v3(GR.green)};
  vec3 dryC = t > 3.5 ? ${v3(GR.gold)} : ${v3(GR.straw)};
  greenC = mix(greenC, ${v3(GR.dusty)}, smoothstep(0.45, 0.8, m2) * ${up('dusty')});
  vec3 c = mix(greenC, dryC, dry);
  float m3 = gNoise(p / ${f(GR.patch)} + 13.1);
  float calm = ${up('calm')};
  float lum = (1.0 + (m1 - 0.5) * ${f(GR.lum1)} * ${up('macro')}) * (1.0 + (m2 - 0.5) * ${f(GR.lum2)} * calm) * (1.0 + (m3 - 0.5) * ${f(GR.lumPatch)} * calm);
  float wearOdds = ${up('wear')};
  float wear = smoothstep(0.72, 0.9, gNoise(p / ${f(GR.wear)} + 21.7) * 0.7 + m3 * 0.3) * wearOdds;
  float tall = t < 2.5 ? 0.85 + 0.15 * m3 : t < 3.5 ? mix(0.45, 1.0, m2) : 0.3 + 0.7 * smoothstep(0.2, 0.7, m3);
  return vec4(c * lum, tall * (1.0 - 0.9 * wear));
}
`
