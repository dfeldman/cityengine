/**
 * PAVED SQUARES (docs/VISUAL-UPGRADE-PLAN.md): Paris parvis and places, San Francisco plazas. They are OSM `paved` areas drawn
 * on the facade material's `ground` variant, and came out as flat tinted planes. render/city.ts marks each with a plaza type in
 * its colour alpha's fraction (PLAZA_CODE_BASE + PLAZA_CODE_STEP × type, above the grass codes, render/grass-glsl.ts) and lays its
 * uvs as METRES along / across the square's longest side, so the courses run with the square. The shader draws the paving
 * arithmetically: no texture, no mesh. Compiled into the ground variant only, with FACADE DETAIL on (level 1 joints and per-slab
 * tone, level 2 adds speckle, mottle and stains); every line fades with its pixel size (fwidth of the uvs, taken in uniform flow).
 *   1 Paris slabs: pale limestone/granite dalles, coursed: each course its own depth, slabs of random length, staggered.
 *   2 Paris setts: small granite pavés laid in segmental arcs (rows bowed across bands), dark sand joints.
 *   3 SF concrete: scored panels, an expansion joint every few, a band of red brick pavers every so many panels.
 * Without a bake tag (PackedArea has no OSM `surface` for plain paving) the Paris type is chosen at runtime: big pieces slabs,
 * smaller ones by a seed (render/city.ts plazaCode).
 */
export const PLAZA_TYPE = { slabs: 1, setts: 2, concrete: 3 }
export const PLAZA_CODE_BASE = 0.8, PLAZA_CODE_STEP = 0.05
export const plazaCode = (type: number): number => PLAZA_CODE_BASE + PLAZA_CODE_STEP * type

export const PZ = {
  /** slabs: course depths (m, a course is one of the two by hash), slab length range (m), joint width (m) and shade */
  courseA: 0.6, courseB: 0.85, slabMin: 0.7, slabMax: 1.25, joint: 0.012, jointShade: 0.72,
  /** slabs: per-slab tone swing, the odds of a darker granite slab and its shade, warmth swing */
  tone: 0.12, darkOdds: 0.08, darkShade: 0.84, warm: 0.05,
  /** slabs: the colour they lean to (multiplies the vertex tint), pale limestone */
  slabTint: [1.12, 1.1, 1.06] as const,
  /** setts: a sett's size (m), a band's width across which a row bows (m), how far it bows (m), joint width (m) and shade */
  sett: 0.13, band: 2.2, bow: 0.35, settJoint: 0.02, settJointShade: 0.55,
  /** setts: per-sett tone swing, the granite's colour lean, how much each sett's crown is lighter than its edge */
  settTone: 0.24, settTint: [1.06, 1.07, 1.1] as const, crown: 0.18,
  /** SF concrete: panel (m), score width (m) and shade, expansion joint every `exp` panels, its width and shade */
  panel: 1.8, score: 0.014, scoreShade: 0.6, exp: 4, expW: 0.03, expShade: 0.5, panelTone: 0.1,
  /** SF concrete: a brick band every `bandEvery` panels (0 = never), its width (m), brick size (m) and colour */
  bandEvery: 6, bandW: 0.9, brickL: 0.2, brickW: 0.1, brick: [0.52, 0.3, 0.24] as const, brickTone: 0.25,
  /** concrete's lean on the tint (paler, cooler than the sandy plaza tint) */
  concTint: [1.02, 1.03, 1.05] as const,
  /** level 2: fine speckle (m) and its swing, broad mottle (m) and swing, stains (m) and strength */
  speck: 0.02, speckAmp: 0.18, mottle: 6.0, mottleAmp: 0.12, stain: 3.0, stainAmt: 0.35,
}
const f = (n: number): string => (Number.isInteger(n) ? `${n}.0` : `${n}`)
const v3 = (a: readonly number[]): string => `vec3(${a.map(f).join(', ')})`

export const PLAZA_GLSL = `
float pzHash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float pzNoise(vec2 p) {
  vec2 i = floor(p), u = fract(p); u = u * u * (3.0 - 2.0 * u);
  return mix(mix(pzHash(i), pzHash(i + vec2(1.0, 0.0)), u.x), mix(pzHash(i + vec2(0.0, 1.0)), pzHash(i + vec2(1.0, 1.0)), u.x), u.y);
}
// a joint of width w centred on d = 0, antialiased by the pixel size fw
float pzLine(float d, float w, float fw) { return 1.0 - smoothstep(w * 0.5, w * 0.5 + fw, abs(d)); }
// p: metres along / across the square; fw: its pixel size (fwidth); tint: the vertex colour; base: what the ground drew
vec3 plazaSurface(float t, vec2 p, vec2 fw, vec3 tint, vec3 base) {
  float pf = max(fw.x, fw.y);
  vec3 c;
  if (t < 1.5) {
    // slabs, coursed along x
    float near = 1.0 - smoothstep(0.15, 0.5, pf / ${f(PZ.courseA)});
    // courses: two depths, chosen per pair of courses, so the rows are not all the same
    float pair = floor(p.y / ${f(PZ.courseA + PZ.courseB)});
    float py = p.y - pair * ${f(PZ.courseA + PZ.courseB)};
    float firstA = step(0.5, pzHash(vec2(pair, 3.1)));
    float d0 = mix(${f(PZ.courseB)}, ${f(PZ.courseA)}, firstA);
    float row = pair * 2.0 + step(d0, py);
    float ry = py < d0 ? py : py - d0;
    float rd = py < d0 ? d0 : ${f(PZ.courseA + PZ.courseB)} - d0;
    float len = mix(${f(PZ.slabMin)}, ${f(PZ.slabMax)}, pzHash(vec2(row, 7.7)));
    float sx = p.x / len + pzHash(vec2(row, 1.3));
    float col = floor(sx);
    vec2 id = vec2(col, row);
    float h = pzHash(id);
    c = tint * ${v3(PZ.slabTint)} * (1.0 + (h - 0.5) * ${f(PZ.tone)} * near);
    c *= 1.0 + vec3(1.0, 0.0, -1.0) * (fract(h * 13.7) - 0.5) * ${f(PZ.warm)} * near;
    c *= mix(1.0, ${f(PZ.darkShade)}, step(1.0 - ${f(PZ.darkOdds)}, fract(h * 31.1)) * near);
    float jx = (fract(sx + 0.5) - 0.5) * len;
    float jy = min(ry, rd - ry);
    float jt = max(pzLine(jx, ${f(PZ.joint)}, fw.x), pzLine(jy, ${f(PZ.joint)}, fw.y));
    c *= 1.0 - jt * ${f(1 - PZ.jointShade)} * near;
#if FACADE_DETAIL > 1
    c *= 1.0 + (pzHash(floor(p / ${f(PZ.speck)})) - 0.5) * ${f(PZ.speckAmp)} * (1.0 - smoothstep(${f(PZ.speck * 0.4)}, ${f(PZ.speck * 1.5)}, pf));
#endif
  } else if (t < 2.5) {
    // setts in segmental arcs: across each band (x) the rows bow by PZ.bow, alternate bands the other way
    float near = 1.0 - smoothstep(0.12, 0.45, pf / ${f(PZ.sett)});
    float bnd = floor(p.x / ${f(PZ.band)});
    float bx = fract(p.x / ${f(PZ.band)}) * 2.0 - 1.0;
    float yb = p.y + ${f(PZ.bow)} * (1.0 - bx * bx);
    float row = floor(yb / ${f(PZ.sett)});
    float sx = p.x / ${f(PZ.sett)} + pzHash(vec2(row, bnd)) ;
    vec2 id = vec2(floor(sx), row);
    float h = pzHash(id + bnd * 17.0);
    vec2 q = vec2(fract(sx), fract(yb / ${f(PZ.sett)})) - 0.5;
    c = tint * ${v3(PZ.settTint)} * (1.0 + (h - 0.5) * ${f(PZ.settTone)} * near);
    // a domed crown: lighter in the middle of each sett
    c *= 1.0 + ${f(PZ.crown)} * (0.5 - 2.0 * dot(q, q)) * near;
    float jw = ${f(PZ.settJoint / PZ.sett)};
    float fx = fw.x / ${f(PZ.sett)}, fy = fw.y / ${f(PZ.sett)};
    float jt = max(pzLine(abs(q.x) - 0.5, jw, fx), pzLine(abs(q.y) - 0.5, jw, fy + abs(bx) * fx));
    // the band's edge: a running row of setts
    jt = max(jt, pzLine((fract(p.x / ${f(PZ.band)} + 0.5) - 0.5) * ${f(PZ.band)}, ${f(PZ.settJoint)}, fw.x));
    c *= 1.0 - jt * ${f(1 - PZ.settJointShade)} * near;
    // far off, the joints darken the whole
    c *= mix(1.0, 1.0 - ${f(2 * PZ.settJoint / PZ.sett * (1 - PZ.settJointShade))}, 1.0 - near);
  } else {
    // SF: scored concrete panels, an expansion joint every few, a brick band now and then
    float near = 1.0 - smoothstep(0.1, 0.4, pf / ${f(PZ.panel)});
    vec2 sc = p / ${f(PZ.panel)};
    vec2 cell = floor(sc);
    vec2 fr = (fract(sc + 0.5) - 0.5) * ${f(PZ.panel)};
    c = tint * ${v3(PZ.concTint)} * (1.0 + (pzHash(cell) - 0.5) * ${f(PZ.panelTone)} * near);
    float jt = max(pzLine(fr.x, ${f(PZ.score)}, fw.x), pzLine(fr.y, ${f(PZ.score)}, fw.y));
    vec2 ex = (fract(sc / ${f(PZ.exp)} + 0.5) - 0.5) * ${f(PZ.panel * PZ.exp)};
    float je = max(pzLine(ex.x, ${f(PZ.expW)}, fw.x), pzLine(ex.y, ${f(PZ.expW)}, fw.y));
    c *= 1.0 - jt * ${f(1 - PZ.scoreShade)} * near - je * ${f(1 - PZ.expShade)} * near;
#if ${PZ.bandEvery} > 0
    // a brick band, centred on every bandEvery-th score line along y, running bond
    float by = (fract(sc.y / ${f(PZ.bandEvery)} + 0.5) - 0.5) * ${f(PZ.panel * PZ.bandEvery)};
    float inBand = 1.0 - smoothstep(${f(PZ.bandW * 0.5)} - fw.y, ${f(PZ.bandW * 0.5)} + fw.y, abs(by));
    if (inBand > 0.0) {
      float nb = 1.0 - smoothstep(0.15, 0.5, pf / ${f(PZ.brickW)});
      float brow = floor(by / ${f(PZ.brickW)});
      float bxs = p.x / ${f(PZ.brickL)} + 0.5 * mod(brow, 2.0);
      vec3 bk = ${v3(PZ.brick)} * (1.0 + (pzHash(vec2(floor(bxs), brow)) - 0.5) * ${f(PZ.brickTone)} * nb);
      float bj = max(pzLine((fract(bxs + 0.5) - 0.5) * ${f(PZ.brickL)}, 0.008, fw.x), pzLine((fract(by / ${f(PZ.brickW)} + 0.5) - 0.5) * ${f(PZ.brickW)}, 0.008, fw.y));
      bk *= 1.0 - bj * 0.35 * nb;
      c = mix(c, bk, inBand);
    }
#endif
  }
#if FACADE_DETAIL > 1
  // broad mottle and stains, the same for every kind
  c *= 1.0 + (pzNoise(p / ${f(PZ.mottle)}) - 0.5) * ${f(PZ.mottleAmp)};
  float st = smoothstep(0.6, 0.9, pzNoise(p / ${f(PZ.stain)} + 23.0)) * (0.6 + 0.4 * pzNoise(p * 1.7));
  c *= 1.0 - st * ${f(PZ.stainAmt)};
#endif
  // the ground page's exposure (render/facade-material.ts: the pages are seen at 0.8)
  return c * 0.80;
}
`
