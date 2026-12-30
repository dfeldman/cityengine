// blank-wall.gdshaderinc — big walls without windows (halls, museums, theatres, stores, the sides of towers): what they are clad with. landmark-surface.gdshaderinc includes it before lmLook().
// A builder asks for it by the quad's uv: x from 40 + 2 * kind to 41 + 2 * kind, y 0..1 (geo/landmarks/blank_wall.hpp BwKind). The face's own colour stays the colour.
// 0 precast concrete, 1 small dark tiles in an aluminium grid, 2 aluminium panels, 3 ribbed metal, 4 perforated metal, 5 render with control joints, 6 small metal shingles, every other one tipped (Moscone's ends)
const float BW_JOINT = 0.018;       // open joint between panels, m
const float BW_JOINT_DARK = 0.62;
const float BW_TONE = 0.15;         // a panel's own tone, +-half; its warmth; how far it hangs out of true (what it mirrors differs)
const float BW_WARM = 0.035;
const float BW_TILT = 0.022;
const float BW_RUN = 0.26;          // runs below the joints and below the coping
const float BW_CLOUD = 0.13;        // the cast's own clouds within a panel
const float BW_PLINTH = 0.75;       // the plinth, m; how dark
const float BW_PLINTH_DARK = 0.50;
const float BW_CONTACT = 0.42;      // the shade where the wall meets the ground, and in its last hand's breadth at a corner
const float BW_RIB = 0.20;          // from rib to rib, m
const float BW_HOLE = 0.045;        // from hole to hole
const vec2 BW_TILE = vec2(0.20, 0.10);
const vec2 BW_SHINGLE = vec2(1.30, 0.62);   // a shingle, m; how far every other one is tipped
const float BW_SHINGLE_TIP = 0.11;
const vec3 BW_ALU = vec3(0.42, 0.43, 0.44);
void bwWall(int kind, vec3 gx, vec3 gy, inout TrMat m, inout vec2 lean) {
  vec3 c = m.alb; float down = (1.0 - lQ.y) * lS.y, side = min(lQ.x, 1.0 - lQ.x) * lS.x;
  vec2 sz = kind == 0 ? (lS.y > 9.0 ? vec2(3.6, 2.4) : vec2(3.0, 1.8)) : kind == 1 ? vec2(3.9, 2.0) : kind == 3 || kind == 6 ? vec2(4.8, 3.6) : kind == 5 ? vec2(4.2, 3.4) : vec2(3.0, 1.2);
  float jw = kind == 1 ? 0.045 : kind == 5 ? 0.012 : BW_JOINT;
  LmB b = lmBlocks(sz, 0.0, 0.0, jw, jw * 1.8); float near = lmFar(sz.y, 0.35, 1.1), r = hash2(b.cell + 3.0), r2 = hash2(b.cell + 8.0), r3 = hash2(b.cell + 15.0);
  float tone = kind == 5 ? 0.35 : kind == 1 ? 0.7 : 1.0; c *= 1.0 + BW_TONE * tone * (r - 0.5) * near; c *= 1.0 + vec3(1.0, 0.1, -1.0) * (BW_WARM * tone * (r2 - 0.5) * near);
  lean += (vec2(r2, r3) - 0.5) * BW_TILT * near * (kind == 0 || kind == 5 ? 0.6 : 1.0);
  float runs = 1.0;
  if (kind == 0) {   // cast in a form: clouds, fine pores, four bolt holes, an arris that catches the light
    c *= 1.0 + BW_CLOUD * near * (vnoise(b.at * vec2(0.9, 1.4) + r * 40.0) + 0.5 * vnoise(b.at * 3.7 + r2 * 40.0) - 0.75); m.rough = 0.84 + 0.1 * r3;
    lmLay(r3 < 0.5 ? M_CONC_FORM : M_CONC_STAIN, 0.6, 0.7, 0.0, gx, gy, c, lean, m.rough);
#if FACADE_DETAIL > 1
    vec2 h_ = abs(abs(b.at - sz * 0.5) - sz * vec2(0.29, 0.26)); c *= 1.0 - 0.5 * (1.0 - smoothstep(0.013, 0.019, length(h_))) * lmFar(0.03, 0.2, 0.7);
#endif
  } else if (kind == 1) {   // tiles, each with its own glaze, in a grid of pale bars
    vec2 q = b.at / BW_TILE; q.x += 0.5 * mod(floor(q.y), 2.0); float k = lmFar(BW_TILE.y, 0.3, 1.0), t = hash2(floor(q) + b.cell * 31.0); c *= 1.0 + 0.42 * (t - 0.5) * k;
    float jx = lmLine(q.x, 0.03, lF.x / BW_TILE.x), jy = lmLine(q.y, 0.06, lF.y / BW_TILE.y); c *= 1.0 - 0.5 * (jx + jy - jx * jy); m.rough = mix(0.42, 0.26 + 0.34 * hash2(floor(q) + 5.0), k); m.f0 = 0.045;
    lean += (vec2(t, hash2(floor(q) + 9.0)) - 0.5) * 0.045 * k; lmScan(M_CONCRETE, 0.9, 0.3, 0.2, 0.0, vec2(r), gx, gy, c, lean, m.rough); runs = 0.5;
  } else if (kind == 5) { m.rough = 0.9; lmLay(M_STUCCO, 0.6, 0.6, 0.0, gx, gy, c, lean, m.rough); }
  else {   // painted or anodised sheet, soft gloss; the middle of a sheet is a little hollow
    m.f0 = 0.05; m.rough = 0.40 + 0.12 * r3; lean += (b.at / sz - 0.5) * 0.02 * near; lmLay(M_METAL_PAINT, 0.45, 0.25, 0.0, gx, gy, c, lean, m.rough); m.rough = clamp(m.rough, 0.32, 0.62); runs = 0.7;
    if (kind == 3) { float u = lP.x / BW_RIB, f = fract(u), k = lmFar(BW_RIB, 0.25, 0.9); lean.x += (f > 0.40 && f < 0.52 ? 0.55 : f > 0.88 ? -0.55 : 0.0) * k; c *= 1.0 - 0.30 * k * smoothstep(0.50, 0.56, f) * (1.0 - smoothstep(0.84, 0.90, f)) - 0.15 * (1.0 - k); }
    if (kind == 6) { vec2 q = lP / BW_SHINGLE; float row = floor(q.y); q.x += 0.5 * mod(row, 2.0); vec2 id = vec2(floor(q.x), row); float k = lmFar(BW_SHINGLE.y, 0.15, 0.60), tip = lmFar(BW_SHINGLE.y, 0.08, 0.45), t = mod(id.x + floor(row * 0.5), 2.0) * 2.0 - 1.0, h = hash2(id + 7.0);
      lean += vec2(t * BW_SHINGLE_TIP, 0.05 + 0.04 * h) * tip; c *= 1.0 + (0.07 * t + 0.10 * (h - 0.5)) * k; c *= 1.0 - 0.42 * lmLine(q.y + 0.03, 0.06, lF.y / BW_SHINGLE.y) - 0.25 * lmLine(q.x, 0.015, lF.x / BW_SHINGLE.x); }
    if (kind == 4) { vec2 q = lP / BW_HOLE; q.x += 0.5 * mod(floor(q.y), 2.0); float k = lmFar(BW_HOLE, 0.25, 0.8); c *= mix(0.74, 1.0 - 0.85 * (1.0 - smoothstep(0.26, 0.34, length(fract(q) - 0.5))), k); }
  }
  if (kind == 1) { c = mix(c, BW_ALU, b.joint * 0.9); m.rough = mix(m.rough, 0.4, b.joint); } else { c *= 1.0 - BW_JOINT_DARK * (kind == 5 ? 0.55 : 1.0) * b.joint; lean += b.lean * 0.34; }
  // rain: from the coping, longer and shorter, and shorter ones again from each joint
  float fine_ = lmFar(0.2, 0.4, 1.4), s = vnoise(vec2(lP.x * 5.0, b.cell.y * 3.0)) * 0.6 + vnoise(vec2(lP.x * 13.0, b.cell.y)) * 0.4;
  c *= 1.0 - BW_RUN * 0.55 * runs * smoothstep(0.45, 0.8, s) * exp(-(sz.y - b.at.y) / (0.35 + 0.9 * r)) * fine_;
  if (lQ.y > 0.0 && lS.y < 90.0) { float t = vnoise(vec2(lP.x * 1.7, 4.0)) * 0.55 + vnoise(vec2(lP.x * 6.1, 9.0)) * 0.45; c *= 1.0 - BW_RUN * runs * smoothstep(0.38, 0.75, t) * exp(-down / (0.8 + 4.5 * vnoise(vec2(lP.x * 0.8, 21.0)))) * lmFar(0.4, 0.4, 1.4); }
  c *= 1.0 - 0.22 * (1.0 - smoothstep(0.0, 0.30, side));
  m.alb = lmWeather(c, kind == 1 ? 0.5 : kind == 0 ? 0.9 : kind == 5 ? 0.6 : 0.3, 0.6 * runs);
  if (vDepth < 140.0 && lPx < 0.3) {   // at the foot: a plinth of darker stone with a lit upper edge, splashes, the shade on the ground line
    float h = vWorld.y - tr_ground(vWorld.xz + lN.xz * 1.2, vWorld.y - 99.0), e = max(lF.y, 0.004), pl = 1.0 - smoothstep(BW_PLINTH - e, BW_PLINTH + e, h);
    if (h > -1.0 && h < 3.0) { m.alb = mix(m.alb, vec3(dot(m.alb, vec3(0.333))) * BW_PLINTH_DARK, pl); m.rough = mix(m.rough, 0.75, pl); float lip = pl * smoothstep(BW_PLINTH - 0.05 - e, BW_PLINTH - 0.05, h); m.alb *= 1.0 + 0.5 * lip; lean.y += 0.4 * lip; m.alb *= 1.0 - BW_CONTACT * exp(-max(h, 0.0) / 0.22); }
  }
}
