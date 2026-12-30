// landmark-surface.gdshaderinc — what the custom buildings are made of (cartoon-material-static.gdshaderinc includes it, after its own helpers and traced.gdshaderinc).
// The builders give each face a colour and, in the alpha, a surface id (geo/landmarks/models.hpp surfaceTag). lmLook() turns the two into stone, brick, slate, zinc, gilding, glass ...:
// what a face is made of comes from its id, then from its colour (a gold-coloured "metal" is gilding, a grey one bare metal, any other paint) and from how it lies.
// Every joint is averaged over the pixel (lmLine), so nothing shimmers far off and nothing has to be faded by hand; tones of single stones go when a stone is a pixel.
// The scanned layers are laid with an own shift for each block, slab or board: no picture repeats. Strengths: the constants (runtime/tune/shaders.conf: shader.landmark-surface.NAME).
const float LM_COURSE = 0.42;       // dressed stone: a course's height, a block's length, its joint, m
const float LM_BLOCK = 1.05;
const float LM_JOINT = 0.011;
const float LM_JOINT_HALO = 0.16;    // dirt that has settled along the joints: how dark, and how wide, m
const float LM_JOINT_WIDE = 0.055;
const float LM_JOINT_DARK = 0.52;   // how much darker a joint is
const float LM_BEVEL = 0.022;       // the worn edge of a block, m, and how far it leans
const float LM_LEAN = 0.34;
const float LM_RENDER_SCAN = 0.60;   // render and stucco: the scan's marks, its relief
const float LM_RENDER_BUMP = 0.7;
const float LM_BLOCK_MARKS = 0.62;   // how strongly blocks differ and are marked
const float LM_BRICK_OWN = 0.40;      // how much of a brick scan's own colour comes through
const float LM_STONE_TONE = 0.22;   // a block's own tone, ±half
const float LM_STONE_WARM = 0.055;  // ... and its warmth
const float LM_STONE_ALB = 0.87;    // the builders' creams are paler than cut limestone
const float LM_STONE_HUE = 0.05;    // limestone is a little warmer than the builders' creams come out under a blue sky
const float LM_STONE_SCAN = 0.34;   // marks of the scan in it
const float LM_MARK = 1.16;         // the palest a mark may be: a bright chip in every block would give the picture away
const float LM_STONE_BUMP = 0.75;
const float LM_ARRIS = 0.03;        // small members (cornices, pilasters): the rounded edge, m, how far it leans, how much paler it is worn
const float LM_ARRIS_LEAN = 0.5;
const float LM_ARRIS_PALE = 0.07;
const float LM_SOOT = 0.34;         // rain runs, black crust under ledges
const float LM_STREAK = 0.22;
const float LM_DRIFT = 0.17;        // broad drifts of tone over a front, metres wide
const float LM_UNDER = 0.24;        // undersides are never washed
const float LM_WHITE_VEIN = 0.30;   // veins in white marble
const float LM_BRICK_W = 0.225;     // brick with its joint, m
const float LM_BRICK_H = 0.072;
const float LM_BRICK_JOINT = 0.010;
const float LM_BRICK_TONE = 0.34;
const float LM_MORTAR = 0.62;
const float LM_BRICK_DULL = 0.28;   // painted brick reds are brighter than burnt clay
const float LM_GRANITE_SPECK = 0.42;
const float LM_CONCRETE_SCAN = 0.75;
const float LM_PLASTER_SCAN = 0.60;
const float LM_PLASTER_BUMP = 0.36;
const float LM_SLATE_W = 0.22;      // a slate as it shows, m
const float LM_SLATE_H = 0.15;
const float LM_SLATE_TONE = 0.30;
const float LM_FLAT_SCAN = 0.55;    // asphalt and roofing felt
const float LM_PANE_LEAN = 0.04;    // a cool dark face is a window if it stands this upright and is at least this wide and high, m; if not it is slate, lead or iron
const float LM_PANE_LEAST = 0.30;
const float LM_SEAM = 0.62;         // standing seams of zinc and copper, m
const float LM_SEAM_LEAN = 0.55;
const float LM_ZINC_METAL = 0.45;   // weathered zinc and lead: part bare metal
const float LM_BARE_METAL = 0.75;
const float LM_PATINA = 0.45;       // brown and black in the verdigris
const float LM_GILT_ROUGH = 0.30;
const float LM_GILT_MIRROR = 0.35;
const float LM_TILE_W = 0.20;       // roof tiles, m
const float LM_TILE_H = 0.24;
const float LM_BOARD = 0.135;       // clapboard, m
const float LM_FRAME = 0.055;       // window frames, m; bars; the biggest pane without one
const float LM_BAR = 0.032;
const float LM_PANE_W = 1.35;
const float LM_FRAME_PALE = 0.52;   // painted sashes, linear
const float LM_FRAME_MID = 0.20;    // ... of a window in a wall that a builder tagged as glass
const float LM_FRAME_DARK = 0.035;
const float LM_DEEP = 0.17;         // how far a pane lies back in its wall, m: the jamb shows from the side
const float LM_REVEAL = 0.14;       // the shade of the wall's thickness on a pane, m
const float LM_GLASS_F0 = 0.075;    // what clear glass gives back square on, and a coated tower's
const float LM_GLASS_COAT = 0.24;
const float LM_LIT = 0.17;          // the share of windows lit after dark, ...
const float LM_LIT_BLOCK = 0.40;    // (an ordinary block of offices or flats)
const float LM_LIT_TOWER = 0.24;
const float LM_LIT_POWER = 0.21;
const float LM_WHOLE = 0.14;        // of a tower's storeys: lit from end to end; gone home
const float LM_HOME = 0.18;
const float LM_ROOF_GLOW = 0.10;    // glass roofs after dark
const float LM_ROOM_DEEP = 4.0;     // a lit room's depth, m
const float LM_CURTAIN = 0.34;      // the share with a curtain to be seen by day; a tower's with a blind
const float LM_BLIND = 0.12;
const float LM_POLISH_NEAR = 45.0;  // polished stone mirrors the street this near, m
const float LM_FLOOD = 0.52;        // the floodlights at a monument's foot; what is left of them high up; how high they reach, m; on fronts that are no monument (a school, an office)
const float LM_FLOOD_TOP = 0.34;
const float LM_FLOOD_REACH = 15.0;
const float LM_FLOOD_PLAIN = 0.10;

const float LM_RUST = 0.45;         // rust breaking through paint on iron
const float LM_SLATE_MOSS = 0.30;   // green on slates; dark growth on tiles; a tile's own tone
const float LM_TILE_MOSS = 0.45;
const float LM_TILE_TONE = 0.36;
const float LM_ZINC_DRIFT = 0.30;   // drifts and pale runs on zinc
const float LM_ZINC_RUN = 0.50;
const float LM_PLANK_TONE = 0.34;   // a plank's own tone; the shadow under a clapboard
const float LM_BOARD_SHADE = 0.50;
const float LM_CONCRETE_RUN = 0.12; // runs below the joints of concrete

// the face: its side and two ways along it; metres along them; metres a pixel; its quad: size, place in it 0..1 (up is up), middle
float lmWear = 1.0;   // how worn this building is: 0.5 new, 1 as most, 1.5 old (geo/landmarks/finish.hpp finishWear; it comes in the surface id's fraction)
vec3 lV = vec3(0.0, 1.0, 0.0);   // to the eye (set before lmLook)
vec3 lN = vec3(0.0), lT = vec3(0.0), lB = vec3(0.0);
vec2 lP = vec2(0.0), lF = vec2(0.0), lS = vec2(0.0), lQ = vec2(0.0), lC = vec2(0.0);
float lPx = 0.0, lUp = 0.0;
bool lWall = false, lLand = true, lMoves = false, lBent = false;   // on a building (weather is only for those); a thing that may move: no marks in world metres; a round body

// the share of a pixel f wide (in periods) that lies on lines w wide about the whole numbers
float lmLine(float u, float w, float f) { u += 0.5 * w; f = max(f, 1e-4); float a = u + 0.5 * f, b = u - 0.5 * f; return clamp((floor(a) * w + min(fract(a), w) - floor(b) * w - min(fract(b), w)) / f, 0.0, 1.0); }
float lmFar(float size, float lo, float hi) { return 1.0 - smoothstep(lo, hi, lPx / size); }   // 1 near .. 0 once a thing this big is no more than a pixel or so

void lmFace(vec3 n, vec3 gx, vec3 gy, vec2 ux, vec2 uy, float bend) {
  lBent = bend > 2e-4; lN = n; lUp = n.y; lWall = abs(n.y) < 0.7;
  if (abs(n.y) > 0.75) { lT = vec3(1.0, 0.0, 0.0); lB = vec3(0.0, 0.0, 1.0); }
  else { float a = atan(n.x, n.z); if (bend > 2e-4) a = floor(a / 0.3926991 + 0.5) * 0.3926991;   // a round body is taken as sixteen flat sides, or the metres along it would race with its normal
    lT = vec3(-cos(a), 0.0, sin(a)); lB = normalize(cross(n, lT)); if (lB.y < 0.0) lB = -lB; }
  lP = vec2(dot(vWorld, lT), lWall && abs(n.y) < 0.12 ? vWorld.y : dot(vWorld, lB));
  float a = dot(gx, lT), b = dot(gx, lB), c = dot(gy, lT), d = dot(gy, lB), det = a * d - b * c; lF = vec2(abs(a) + abs(c), abs(b) + abs(d)); lPx = max(max(lF.x, lF.y), 1e-4);
  det = abs(det) < 1e-12 ? 1e-12 : det;
  vec2 gu = vec2(d * ux.x - b * uy.x, a * uy.x - c * ux.x) / det, gv = vec2(d * ux.y - b * uy.y, a * uy.y - c * ux.y) / det; vec2 q = fract(vUV); if (vUV.x > 0.9999 && vUV.x < 1.0001) q.x = 0.9999; if (vUV.y > 0.9999 && vUV.y < 1.0001) q.y = 0.9999;
  if (abs(gu.y) > abs(gu.x)) { vec2 t = gu; gu = gv; gv = t; q = q.yx; }
  if (gv.y < 0.0) q.y = 1.0 - q.y; if (gu.x < 0.0) q.x = 1.0 - q.x;
  lS = 1.0 / max(vec2(length(gu), length(gv)), vec2(1e-3)); lQ = q; lC = lP + (0.5 - q) * lS;
}

struct LmB { vec2 cell; vec2 at; float joint; vec2 lean; };   // which block; the place in it, m; the joint's share of the pixel; how its edge leans
LmB lmBlocks(vec2 sz, float shift, float vary, float jw, float bevel) {
  LmB b; float v = lP.y / sz.y, row = floor(v), L = sz.x * (1.0 + vary * (hash2(vec2(row, 3.7)) - 0.5)), u = lP.x / L + shift * row + vary * hash2(vec2(row, 9.1)); b.cell = vec2(floor(u), row); b.at = vec2(fract(u) * L, fract(v) * sz.y);
  float jx = lmLine(u, jw / L, lF.x / L), jy = lmLine(v, jw / sz.y, lF.y / sz.y); b.joint = jx + jy - jx * jy;
  vec2 d = vec2(fract(u) < 0.5 ? b.at.x : b.at.x - L, fract(v) < 0.5 ? b.at.y : b.at.y - sz.y); b.lean = -sign(d) * (1.0 - smoothstep(vec2(0.3 * jw), vec2(bevel), abs(d))) * clamp(1.0 - lF / (bevel * 1.5), 0.0, 1.0);
  return b;
}
// a scanned layer: its marks times the colour (the colour keeps its hue), its relief into the normal, a share of its roughness
void lmScan(int k, float size, float amount, float bump, float rk, vec2 off, vec3 gx, vec3 gy, inout vec3 alb, inout vec2 lean, inout float rough) {
  float far_ = lmFar(size, 0.03, 0.12); if (lMoves || !tr_scans || far_ < 0.02) return;
  vec2 u = (lP + off * 7.0) / size, ux = vec2(dot(gx, lT), dot(gx, lB)) / size, uy = vec2(dot(gy, lT), dot(gy, lB)) / size; vec3 c = textureGrad(tr_matC, vec3(u, float(k)), ux, uy).rgb, r = textureGrad(tr_matN, vec3(u, float(k)), ux, uy).rgb;
  float g = dot(c * c * (0.3 + 0.7 * c), vec3(0.333)) / dot(TR_M[k].rgb, vec3(0.333)); alb *= mix(1.0, clamp(g, 0.35, LM_MARK), amount * far_); lean += (r.xy - 0.5) * 2.0 * bump; rough = mix(rough, clamp(r.z, 0.2, 1.0), rk * far_);
}
// years of weather on a wall: broad drifts, rain runs, dirt at the foot, unwashed undersides. dirt: how much this stuff takes on
vec3 lmWeather(vec3 c, float dirt, float runs) {
  if (!lLand) return c; dirt *= lmWear; runs *= lmWear;
  float broad = vnoise(lP / vec2(5.3, 7.9) + 3.0) * 0.6 + vnoise(lP / vec2(1.7, 2.3) + 17.0) * 0.4 - 0.5; c *= 1.0 + 2.0 * LM_DRIFT * dirt * broad;
  if (lWall) {
    float s = vnoise(vec2(lP.x * 2.6, lP.y * 0.11 + 5.0)) * (0.45 + 0.55 * vnoise(vec2(lP.x * 0.6, lP.y * 0.35))) * lmFar(0.4, 0.4, 1.4); c *= 1.0 - LM_STREAK * runs * smoothstep(0.34, 0.75, s);
    bool open_ = lS.y > 1.1 && lS.x > 0.5 && lS.y < 60.0; float k_ = min(1.0, lS.y * 0.4);
    c *= wr_years(lP, lPx, vDepth < 140.0 && lPx < 0.3 ? vWorld.y - tr_ground(vWorld.xz + lN.xz * 1.2, vWorld.y - 99.0) : 99.0, open_ ? (1.0 - lQ.y) * lS.y : 99.0, dirt * (open_ ? k_ : 1.0), runs * k_);   // (wall-relief.gdshaderinc)
#if FACADE_DETAIL > 1
    float crust = smoothstep(0.60, 0.82, vnoise(lP / vec2(3.1, 4.7) + 23.0)) * (0.3 + 0.7 * vnoise(vec2(lP.x * 1.6, lP.y * 0.3) + 9.0)); c = mix(c, vec3(dot(c, vec3(0.333))) * vec3(1.0, 0.97, 0.92), 0.45 * crust * dirt) * (1.0 - LM_SOOT * dirt * crust);
#endif
  } else if (lUp < -0.3) c *= 1.0 - LM_UNDER * dirt;
  return c;
}
// the worn, rounded edge of a small member
void lmArris(inout vec3 c, inout vec2 lean) {
#if FACADE_DETAIL > 1
  float s = min(lS.x, lS.y); if (s > 1.7 || s < 0.07 || max(lS.x, lS.y) > 60.0 || lPx > LM_ARRIS) return;
  float w = min(LM_ARRIS, s * 0.2); vec2 d = min(lQ, 1.0 - lQ) * lS, e = (1.0 - smoothstep(vec2(0.0), vec2(w), d)) * clamp(1.0 - lPx / w, 0.0, 1.0); lean += sign(lQ - 0.5) * e * LM_ARRIS_LEAN; c *= 1.0 + LM_ARRIS_PALE * max(e.x, e.y);
#endif
}

// ---- stone ----
// a layer of the library laid on the face (scan.gdshaderinc)
void lmLay(int k, float amount, float bump, float own, vec3 gx, vec3 gy, inout vec3 c, inout vec2 lean, inout float rough) {
  if (lMoves) return; vec3 nn = lN; tr_lay(k, 0.0, amount * mix(0.7, 1.0, clamp(lmWear, 0.0, 1.0)), bump, own, 0.0, lT * lP.x + lB * lP.y, gx, gy, lN, c, nn, rough); float d = max(dot(nn, lN), 0.2); lean += vec2(dot(nn, lT), dot(nn, lB)) / d;
}
void lmStone(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy, float white, float size) {
  vec3 c = m.alb * mix(LM_STONE_ALB, 1.0, white) * vec3(1.0 + (1.0 - white) * LM_STONE_HUE * vec3(0.6, -0.1, -1.4)); m.rough = 0.86; float which = hash2(floor(m.alb.rg * 90.0) + 3.0);   // one house, one quarry
  int k = white > 0.5 ? M_MARBLE : which < 0.40 ? M_LIME_WORN : which < 0.62 ? M_LIME_BEDDED : which < 0.78 ? M_LIME_CRACK : M_LIME;
  if (lWall && lS.y > 0.5 * LM_COURSE * size && lS.x > 0.35 && !lMoves) {
    TrGround g = tr_blocks(k, vec2(LM_BLOCK, LM_COURSE) * size, 1, LM_JOINT, lP, vec2(dot(gx, lT), dot(gx, lB)), vec2(dot(gy, lT), dot(gy, lB)), 0.0); vec3 rel = mix(vec3(dot(g.rel, vec3(0.333))), g.rel, 0.7); c = mix(c * mix(vec3(1.0), rel, LM_BLOCK_MARKS), g.own, g.bare * 0.6); lean += g.lean; m.rough = mix(m.rough, g.rough, 0.6);
  } else lmLay(k, 0.8, 0.8, 0.0, gx, gy, c, lean, m.rough);
  if (white > 0.5) m.rough = 0.55; lmArris(c, lean); m.alb = lmWeather(c, white > 0.5 ? 0.75 : 1.0, 1.0);
}
void lmBrick(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) {
  vec3 c = mix(m.alb, vec3(dot(m.alb, vec3(0.3, 0.59, 0.11))) * vec3(1.35, 0.95, 0.72), LM_BRICK_DULL); m.rough = 0.88; float L = dot(m.alb, vec3(0.3, 0.59, 0.11)), which = hash2(floor(m.alb.rg * 90.0) + 3.0);
  if (lWall) lmLay(m.alb.g > 0.62 * m.alb.r ? M_BRICK_YELLOW : L < 0.055 ? M_BRICK_DARK : which < 0.35 ? M_BRICK_OLD : which < 0.6 ? M_BRICK_BROWN : M_BRICK_RED, 1.0, 1.0, LM_BRICK_OWN, gx, gy, c, lean, m.rough);
  m.alb = lmWeather(c, 0.85, 0.9);
}
void lmGranite(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy, float gloss) {
  vec3 c = m.alb; float L = dot(c, vec3(0.333)); LmB b = lmBlocks(vec2(1.5, 0.9), 0.0, 0.0, 0.006, 0.008); float r = hash2(b.cell + 5.0), k = lmFar(0.9, 0.35, 1.1);
  if (lWall) { c *= 1.0 + 0.10 * (r - 0.5) * k; c *= 1.0 - 0.5 * b.joint; lean += b.lean * 0.3; }
  lmLay(lWall ? M_GRANITE_FACE : M_GRANITE, 0.8, 0.5 * (1.0 - gloss), 0.0, gx, gy, c, lean, m.rough);
  float n1 = lmFar(0.012, 0.35, 1.3), n2 = lmFar(0.05, 0.35, 1.3);   // crystals: black mica, grey quartz, feldspar of the stone's own colour
  if (n2 > 0.01) { vec2 q = lP / 0.012; float s = n1 > 0.01 ? hash2(floor(q + vnoise(q * 0.7) * 1.3)) : 0.5, t = vnoise(lP / 0.03 + 5.0); c *= 1.0 + LM_GRANITE_SPECK * n1 * ((s > 0.8 ? -0.9 : s < 0.25 ? 0.5 : 0.0) + 0.05) + 0.3 * LM_GRANITE_SPECK * n2 * (t - 0.5); }
  m.rough = mix(0.72, 0.34, gloss); m.f0 = 0.045; m.alb = lmWeather(c, 0.45, 0.5); m.coat = gloss * (1.0 - smoothstep(0.6, 1.0, vDepth / LM_POLISH_NEAR)) * 0.8 * (1.0 - b.joint);
}
void lmTerracotta(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) {
  vec3 c = m.alb; if (lWall) { LmB b = lmBlocks(vec2(0.60, 0.45), 0.5, 0.0, 0.006, 0.02); float k = lmFar(0.45, 0.35, 1.1), up = step(0.3, min(lS.x, lS.y)); c *= 1.0 + 0.09 * (hash2(b.cell + 2.0) - 0.5) * k; c *= 1.0 - 0.45 * b.joint * up; lean += b.lean * 0.3 * up; }
  m.rough = 0.42; lmLay(M_PLASTER, 0.25, 0.25, 0.0, gx, gy, c, lean, m.rough); m.rough = min(m.rough, 0.5); lmArris(c, lean); m.f0 = 0.05; m.alb = lmWeather(c, 0.7, 0.8);
}
void lmConcrete(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) {
  vec3 c = m.alb; m.rough = 0.88; vec2 off = vec2(0.0); float s = min(lS.x, lS.y);
  if (lWall && s > 1.0) {
    LmB b = lmBlocks(vec2(3.0, 1.8), 0.0, 0.0, 0.012, 0.02); float k = lmFar(1.8, 0.35, 1.1), r = hash2(b.cell + 3.0); off = vec2(r, hash2(b.cell + 8.0)) * k; c *= 1.0 + 0.09 * (r - 0.5) * k; c *= 1.0 - 0.4 * b.joint; lean += b.lean * 0.3;
    c *= 1.0 - LM_CONCRETE_RUN * smoothstep(0.35, 0.8, vnoise(vec2(lP.x * 5.0, b.cell.y * 3.0))) * smoothstep(0.7, 1.8, b.at.y) * lmFar(0.2, 0.4, 1.4);   // runs from the joint above
#if FACADE_DETAIL > 1
    vec2 h_ = abs(abs(b.at - vec2(1.5, 0.9)) - vec2(0.75, 0.45)); float hole = 1.0 - smoothstep(0.012, 0.018, length(h_)); c *= 1.0 - 0.6 * hole * lmFar(0.03, 0.2, 0.7);
#endif
  }
  lmLay(lWall && s > 1.0 ? (hash2(floor(m.alb.rg * 90.0) + 3.0) < 0.5 ? M_CONC_FORM : lmWear > 1.2 ? M_CONC_OLD : M_CONC_STAIN) : M_CONCRETE, 0.65, 0.7, 0.0, gx, gy, c, lean, m.rough); lmArris(c, lean); m.alb = lmWeather(c, 0.9, 1.2);
}
void lmPlaster(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy, float amount) {
  vec3 c = m.alb; m.rough = mix(0.62, 0.9, amount);
  if (lWall && amount > 0.7 && min(lS.x, lS.y) > 0.8 && !lMoves) {   // render on a wall: one of five kinds a house, joints where the storeys were cast or the plasterer stopped
    float which = hash2(floor(m.alb.rg * 90.0) + 7.0); lmLay(which < 0.30 ? M_STUCCO : which < 0.52 ? M_PLASTER_OLD : which < 0.76 ? M_PLASTER_DIRTY : which < 0.90 ? M_PLASTER_PATCH : M_PLASTER_CRACK, LM_RENDER_SCAN * amount, LM_RENDER_BUMP * amount, 0.0, gx, gy, c, lean, m.rough);
    if (lS.y > 3.4) { LmB b = lmBlocks(vec2(5.4, 3.1), 0.0, 0.0, 0.012, 0.018); c *= 1.0 - 0.38 * b.joint; lean += b.lean * 0.3; c *= 1.0 + 0.05 * (hash2(b.cell + 1.0) - 0.5) * lmFar(3.1, 0.35, 1.1); }
  } else lmScan(1, 2.3, LM_PLASTER_SCAN * amount, LM_PLASTER_BUMP * amount, 0.1, vec2(0.0), gx, gy, c, lean, m.rough);
  lmArris(c, lean); m.alb = lmWeather(c, 0.75 * amount, amount);
}
// a flat near-black face stands for an open arch or a passage: the ray goes on into a vaulted place of stone, daylight on its floor, dark at the back
const float LM_CAVE = 4.0;          // how deep, m; how far the daylight reaches in; the darkness left
const float LM_CAVE_LIGHT = 1.7;
const float LM_CAVE_LEFT = 0.09;
void lmCave(inout TrMat m, inout vec2 lean) {
  float h = vDepth < 160.0 ? max(vWorld.y - tr_ground(vWorld.xz + lN.xz * 1.2, vWorld.y - 99.0), 0.02) : 3.0, vn = max(dot(lV, lN), 0.06), t = LM_CAVE / vn, tf = lV.y > 0.01 ? h / lV.y : 1e4; bool floor_ = tf < t; t = min(t, tf);
  vec3 at = vWorld - lV * t; float in_ = vn * t; vec2 q = floor_ ? at.xz : vec2(dot(at, lT), at.y); vec2 sz = floor_ ? vec2(0.6, 0.6) : vec2(LM_BLOCK, LM_COURSE), g = q / sz; g.x += 0.5 * mod(floor(g.y), 2.0); vec2 d = min(fract(g), 1.0 - fract(g)) * sz;
  float joint = (1.0 - smoothstep(0.004, 0.012 + lPx, min(d.x, d.y))) * lmFar(0.2, 0.3, 1.2), light = LM_CAVE_LEFT + (floor_ ? 0.75 : 0.40) * exp(-in_ / LM_CAVE_LIGHT); m.alb = (floor_ ? vec3(0.25, 0.24, 0.225) : vec3(0.40, 0.37, 0.31)) * (1.0 - 0.4 * joint) * (0.88 + 0.24 * hash2(floor(g))) * light; m.rough = 0.95; m.ao = 0.8; lean = vec2(0.0);
}
// ---- roofs ----
void lmSlate(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) {
  vec3 c = m.alb; LmB b = lmBlocks(vec2(LM_SLATE_W, LM_SLATE_H), 0.5, 0.0, 0.005, 0.02); float r = hash2(b.cell), r2 = hash2(b.cell + 11.0), k = lmFar(LM_SLATE_H, 0.5, 1.5), k2 = lmFar(1.2, 0.3, 1.0);
  c *= 1.0 + LM_SLATE_TONE * (r - 0.5) * k; c *= mix(vec3(1.0), r2 < 0.3 ? vec3(0.94, 0.98, 1.08) : r2 > 0.8 ? vec3(1.06, 0.99, 0.95) : vec3(1.0), k); c *= 1.0 - 0.5 * b.joint * k; c *= 1.0 + 0.22 * (vnoise(lP / vec2(1.3, 0.5)) - 0.5) * k2;
  lean += vec2((r2 - 0.5) * 0.06, -0.10 * k) + b.lean * vec2(0.12, 0.25); m.rough = 0.58 + 0.14 * r * k; m.f0 = 0.045; lmScan(6, 0.9, 0.4, 0.35, 0.0, vec2(r, r2) * k, gx, gy, c, lean, m.rough);
  m.alb = mix(c, c * vec3(0.86, 0.98, 0.74), LM_SLATE_MOSS * smoothstep(0.62, 0.85, vnoise(lP / vec2(2.7, 1.9) + 4.0))) * (1.0 + 0.2 * (vnoise(lP / vec2(6.0, 9.0)) - 0.5));
}
void lmSeams(inout float edge, inout vec2 lean, float wide, float cross_) {   // standing seams up the slope, a lap across it now and then
  float u = lP.x / wide, d = (fract(u + 0.5) - 0.5) * wide, w = 0.022, near = clamp(1.0 - lF.x / (w * 1.4), 0.0, 1.0), row = floor(u + 0.5); lean.x += sign(d) * smoothstep(w, w * 0.4, abs(d)) * LM_SEAM_LEAN * near; edge = lmLine(u, 0.05 / wide, lF.x / wide) * 0.8;
  float v = lP.y / cross_ + hash2(vec2(floor(u), 5.0)); edge = max(edge, lmLine(v, 0.012 / cross_, lF.y / cross_));
}
void lmZinc(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) {
  vec3 c = m.alb; float e = 0.0; if (min(lS.x, lS.y) > 0.9) lmSeams(e, lean, LM_SEAM, 2.0); float k = lmFar(LM_SEAM, 0.35, 1.1); c *= 1.0 + 0.10 * (hash2(vec2(floor(lP.x / LM_SEAM), floor(lP.y / 2.0) + 3.0)) - 0.5) * k; c *= 1.0 - 0.32 * e;
  c *= 1.0 + LM_ZINC_DRIFT * (vnoise(lP / vec2(2.1, 3.3) + 8.0) * 0.6 + vnoise(lP / vec2(0.5, 1.6)) * 0.4 - 0.5); c = mix(c, vec3(dot(c, vec3(0.333))) * 1.25, LM_ZINC_RUN * smoothstep(0.55, 0.85, vnoise(vec2(lP.x * 3.0, lP.y * 0.35) + 12.0)) * lmFar(0.35, 0.4, 1.3));
  m.rough = 0.46; m.metal = LM_ZINC_METAL; lmLay(lmWear > 1.2 ? M_ZINC_OLD : M_ZINC, 0.6, 0.35, 0.0, gx, gy, c, lean, m.rough); m.rough = max(m.rough, 0.36); m.alb = c;
}
void lmCopper(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) {
  vec3 c = m.alb; float e = 0.0; if (min(lS.x, lS.y) > 0.9) lmSeams(e, lean, LM_SEAM, 1.8); float run = vnoise(vec2(lP.x * 3.4, lP.y * 0.28)) * lmFar(0.3, 0.4, 1.4), blot = vnoise(lP / vec2(1.1, 1.5) + 6.0) * 0.6 + vnoise(lP * 2.7) * 0.4;
  float dark = clamp(smoothstep(0.52, 0.9, run) * 0.7 + smoothstep(0.56, 0.86, blot) * 0.8 + e * 0.5, 0.0, 1.0) * LM_PATINA; vec3 brown = vec3(0.10, 0.085, 0.062) * (0.6 + dot(c, vec3(1.0)));
  c = mix(c * (1.0 + 0.24 * (vnoise(lP / vec2(0.6, 2.4) + 2.0) - 0.4)), brown, dark); m.rough = 0.66; m.metal = 0.25 * dark; lmLay(M_BRONZE, 0.6, 0.4, 0.0, gx, gy, c, lean, m.rough); m.rough = max(m.rough, 0.45); m.alb = c;
}
void lmTile(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) {
  vec3 c = m.alb; LmB b = lmBlocks(vec2(LM_TILE_W, LM_TILE_H), 0.5, 0.0, 0.006, 0.03); float r = hash2(b.cell + 1.0), k = lmFar(LM_TILE_H, 0.4, 1.4), x = b.at.x / LM_TILE_W - 0.5; c *= 1.0 + LM_TILE_TONE * (r - 0.5) * k; c = mix(c, c * vec3(1.1, 0.82, 0.68), step(0.82, hash2(b.cell + 9.0)) * k); c *= 1.0 - 0.5 * b.joint * k; c *= 1.0 - 0.3 * k * smoothstep(0.75, 1.0, b.at.y / LM_TILE_H);
  lean += vec2(x * 0.75, -0.14) * k; m.rough = 0.8; lmScan(1, 0.7, 0.5, 0.5, 0.1, vec2(r, r * 3.0) * k, gx, gy, c, lean, m.rough); m.alb = mix(c, vec3(0.13, 0.13, 0.08), LM_TILE_MOSS * smoothstep(0.58, 0.86, vnoise(lP / vec2(1.9, 1.4) + 4.0) * 0.7 + vnoise(lP * 2.3) * 0.3));
}
// ---- metal and wood ----
void lmMetal(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy, vec3 paint) {
  float hi = max(paint.r, max(paint.g, paint.b)), lo = min(paint.r, min(paint.g, paint.b)), sat = (hi - lo) / max(hi, 0.01), L = dot(paint, vec3(0.3, 0.59, 0.11)); vec3 c = m.alb; float big = min(lS.x, lS.y), e = 0.0;
  if (paint.r > 0.6 && paint.b < 0.47 * paint.r && paint.g > 0.62 * paint.r && paint.g < 0.9 * paint.r) {   // gilding
    m.metal = 1.0; m.rough = LM_GILT_ROUGH; m.alb = mix(vec3(0.80, 0.58, 0.26), c * 1.2, 0.35) * (0.92 + 0.16 * vnoise(lP * 3.0)); lmLay(M_ZINC, 0.3, 0.35, 0.0, gx, gy, m.alb, lean, m.rough); m.rough = min(m.rough, LM_GILT_ROUGH * 1.4); m.mirror = vDepth < 80.0 ? LM_GILT_MIRROR : 0.0; return;
  }
  if (lLand && lWall && big > 2.2 && L > 0.3) { LmB b = lmBlocks(vec2(1.2, 2.4), 0.0, 0.0, 0.010, 0.014); float k = lmFar(1.2, 0.35, 1.1); c *= 1.0 + 0.07 * (hash2(b.cell) - 0.5) * k; c *= 1.0 - 0.55 * b.joint; lean += b.lean * 0.3 + (vec2(hash2(b.cell + 4.0), hash2(b.cell + 6.0)) - 0.5) * 0.02 * k; e = b.joint; }   // cladding sheets
  if (sat > 0.22 || L < 0.24 || L > 0.80) {   // paint on iron or steel: runs of rust and dust, a soft gloss
    m.rough = L < 0.24 ? 0.46 : 0.5; m.f0 = 0.045; lmLay(lmWear > 1.2 ? M_METAL_FLAKE : M_METAL_PAINT, 0.6, 0.4, 0.0, gx, gy, c, lean, m.rough); m.rough = clamp(m.rough, 0.34, 0.7); m.alb = lmWeather(c, 0.45, 0.6);
    if (lLand) { float rust = smoothstep(0.70, 0.86, vnoise(lP * vec2(2.3, 0.9) + 3.0) * 0.55 + vnoise(lP * 7.0) * 0.45) * lmFar(0.14, 0.4, 1.4); m.alb = mix(m.alb, vec3(0.16, 0.06, 0.025), LM_RUST * rust); m.rough = mix(m.rough, 0.9, rust); } lmArris(m.alb, lean);
  } else { m.metal = LM_BARE_METAL; m.rough = 0.36; lmLay(M_IRON, 0.5, 0.25, 0.0, gx, gy, c, lean, m.rough); m.rough = clamp(m.rough, 0.28, 0.6); m.alb = lmWeather(c, 0.35, 0.5); lmArris(m.alb, lean); }
}
void lmBoards(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) {   // clapboard: each board leans out over the one below
  vec3 c = m.alb; float v = lP.y / LM_BOARD, row = floor(v), f = fract(v), k = lmFar(LM_BOARD, 0.35, 1.2); float seg = floor(lP.x / 3.4 + hash2(vec2(row, 2.0))); vec2 off = vec2(hash2(vec2(row, seg)), hash2(vec2(row, seg + 5.0))) * k;
  if (lWall && min(lS.x, lS.y) > 0.5) { c *= 1.0 + 0.07 * (off.x - 0.5) * k; c *= 1.0 - LM_BOARD_SHADE * lmLine(v, 0.10, lF.y / LM_BOARD) * mix(0.6, 1.0, k); lean.y += 0.07 * k - 0.5 * (1.0 - smoothstep(0.02, 0.12, f)) * k; }
  m.rough = 0.55; lmScan(4, 1.1, 0.12, 0.4, 0.2, off, gx, gy, c, lean, m.rough); lmArris(c, lean); m.alb = lmWeather(c, 0.5, 0.7);
}
void lmPlanks(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) {
  vec3 c = m.alb; bool door = lWall && lS.x < 3.5; float W = door ? 0.14 : 0.20; vec2 p = door ? lP.yx : lP; vec2 f = door ? lF.yx : lF; float v = p.y / W, row = floor(v), k = lmFar(W, 0.35, 1.2), seg = door ? 0.0 : floor(p.x / 2.6 + hash2(vec2(row, 3.1))); vec2 off = vec2(hash2(vec2(row, seg)), hash2(vec2(row, seg + 7.0))) * k;
  c *= 1.0 + LM_PLANK_TONE * (off.x - 0.5) * k; c *= 1.0 - 0.7 * lmLine(v, 0.008 / W, f.y / W); if (!door) c *= 1.0 - 0.6 * lmLine(p.x / 2.6 + hash2(vec2(row, 3.1)), 0.003, f.x / 2.6); float g = vnoise(vec2(p.x * 1.3, p.y * 38.0) + off * 9.0); c *= 1.0 + 0.30 * (g - 0.5) * lmFar(0.03, 0.4, 1.4);
  m.rough = 0.72; lmLay(lmWear > 1.2 ? M_WOOD_GREY : M_WOOD_OAK, 0.6, 0.6, 0.0, gx, gy, c, lean, m.rough); m.rough = max(m.rough, 0.5); m.alb = lmWeather(c, 0.5, 0.5);
}

// a plain room behind a lit pane: its box is met by the eye's ray; how bright the place is that it meets. rel: from the room's middle, m
float lmRoom(vec3 v, vec2 rel, vec2 half_, float key) {
  float dn = max(dot(v, lN), 0.05), deep = LM_ROOM_DEEP * (0.7 + 0.8 * fract(key * 7.9)); vec2 d = -vec2(dot(v, lT), dot(v, lB)); d += step(abs(d), vec2(1e-4)) * 1e-4; rel = clamp(rel, -half_, half_);
  vec2 e = (sign(d) * half_ - rel) / d; float tz = deep / dn, t = min(tz, min(e.x, e.y)); vec2 q = rel + d * t; float z = t * dn / deep;
  if (t == e.y) return d.y > 0.0 ? 1.5 - 0.7 * z + 1.6 * smoothstep(0.30, 0.12, length(vec2(q.x / 1.6, (z - 0.45) * deep / 1.6))) : 0.28 + 0.2 * z;   // ceiling with its lamp; floor
  float low = smoothstep(-half_.y, half_.y, q.y); if (t == e.x) return (0.45 + 0.45 * low) * (1.0 - 0.25 * z);
  float w = (0.55 + 0.45 * low), u = q.x + key * 9.0, h_ = q.y + half_.y; w *= 1.0 - 0.6 * step(h_, 0.75 + 0.9 * step(0.55, hash2(vec2(floor(u / 0.8), key * 31.0)))) * step(0.3, hash2(vec2(floor(u / 0.8), key * 57.0)));   // cupboards, sofas, tables against the back wall
  return w * (1.0 - 0.45 * step(abs(q.x - 0.7 + 1.4 * fract(key * 3.3)), 0.45) * step(abs(h_ - 1.75), 0.28));   // a picture
}
// ---- a tower's glass wall (glass.gdshaderinc). A builder may tell the frames' colour and that this is a lobby with the whole numbers of its uv (geo/landmarks/tower.hpp glassCode)
const float LM_COAT_LO = 0.13, LM_COAT_HI = 0.34;   // what a tower's glass throws back square on, dark glass .. pale
const float LM_SHEET = 30.0;        // a pane taller than this is a whole wall, m
vec3 lmTower(vec3 paint, float lum, vec2 N, vec3 v, float night_) {
  GlWall w; w.n = lN; w.T = lT; w.B = lB; w.f = lF; w.cell = lS / N; vec2 told = floor(vUV / 128.0); bool coded = told.x > 0.5 && told.x < 16.5; w.p = coded ? mod(vUV, 128.0) * lS : lQ * lS; w.glass = tr_lin(paint); w.key = coded ? 0.0 : floor((lP.x - w.p.x) * 0.5 + 0.137); w.house = fract(dot(paint, vec3(7.31, 3.17, 5.93))); w.up = 99.0; w.hall = false; w.sheet = coded || lS.y > LM_SHEET; w.blinds = GL_BLIND; w.blind = vec3(0.46, 0.45, 0.42);
  w.coat = mix(LM_COAT_LO, LM_COAT_HI, smoothstep(0.12, 0.62, lum)); if (!coded) { w.metal = vec3(0.10); w.mull = lS.x < 3.0 && lS.y < 6.0 ? 0.6 : 0.0; w.span = 0.0; }
  else { float g = (told.x - 1.0) / 15.0; w.hall = told.y > 3.5; float tone = mod(told.y, 4.0); w.metal = tr_lin(g * (tone < 0.5 ? vec3(1.0) : tone < 1.5 ? vec3(1.08, 0.97, 0.80) : tone < 2.5 ? vec3(0.94, 1.0, 1.08) : vec3(1.0))); w.mull = 1.0; w.span = GL_SPAN; if (tone > 2.5) { w.blinds = GL_SHUTTERS; w.coat = 0.12; w.blind = vec3(0.95, 0.60, 0.30); w.span = 0.0; } }
  if (w.sheet) w.up = vWorld.y - tr_ground(vWorld.xz + lN.xz * 1.6, vWorld.y - 99.0);
  return gw_wall(w, vWorld, v, night_);
}
// ---- windows: a frame, bars, what is behind, and the street in the pane ----
const vec3 LM_PALACE_FRAME = vec3(0.40, 0.375, 0.32);
vec3 lmGlass(vec3 paint, bool tagged, vec3 v, float night_, out vec3 frame, out float framed) {
  if (max(lS.x, lS.y) > 300.0) { lS = vec2(1.5, 3.6); lQ = fract(lP / lS); lC = lP + (0.5 - lQ) * lS; }   // no quad of its own: a plain grid
  float lum = dot(paint, vec3(0.3, 0.59, 0.11)); bool coded = vUV.x > 127.5 && vUV.x < 2175.5, house = vUV.x > 59.9 && vUV.x < 61.1, tower = tagged && !house && (coded || !(lS.x < 2.3 && lS.y < 3.6 && lS.x > 0.5 && lum < 0.42)); if (tagged && coded && abs(lUp) < 0.2) { framed = 0.0; frame = vec3(0.0); return lmTower(paint, lum, vec2(1.0), v, night_); } vec2 N = vec2(1.0); if (lS.x > 2.4) N.x = floor(lS.x / LM_PANE_W + 0.5); else if (lS.x > 0.85 && !tower) N.x = 2.0; if (tower && lS.y > 5.2) N.y = floor(lS.y / 3.6 + 0.5);
  if (tower && abs(lUp) < 0.2) { framed = 0.0; frame = vec3(0.0); return lmTower(paint, lum, max(N, vec2(1.0)), v, night_); }
  if (!tower && min(lS.x, lS.y) > 0.45 && !(paint.r < 0.15 && paint.g > 1.1 * paint.b)) {   // the pane lies back in the wall: seen from the side a jamb, the lintel or the sill is in the way
    float deep = min(LM_DEEP, 0.3 * min(lS.x, lS.y)); vec2 to = -vec2(dot(v, lT), dot(v, lB)) / max(dot(v, lN), 0.12) * deep, at = lQ * lS + to, over = max(-at, at - lS);
    if (max(over.x, over.y) > 0.0) { bool side = over.x * abs(to.y) > over.y * abs(to.x); framed = 1.0; float in_ = clamp(1.0 - (side ? over.x / max(abs(to.x), 1e-3) : over.y / max(abs(to.y), 1e-3)), 0.0, 1.0); frame = vec3(0.36, 0.33, 0.27) * (side ? 0.80 : at.y < 0.0 ? 1.0 : 0.45) * (1.0 - 0.45 * in_); return vec3(0.0); }
    lP += at - lQ * lS; lQ = clamp(at / lS, 0.0001, 0.9999);
  }
  vec2 g = lQ * N, cell = floor(g), sz = lS / N, q = fract(g), mid = lP + ((cell + 0.5) / N - lQ) * lS; if (!tower || lS.x < 3.0) mid = lC;
  // the frame, and thin bars across it
  vec2 d = min(q, 1.0 - q) * sz, o = min(lQ, 1.0 - lQ) * lS; float wf = tower ? 0.03 : LM_FRAME * 0.75, a = 0.0; bool grand = lS.y > 4.2 && !tower; vec2 h2 = max(lF, vec2(1e-3));
  framed = max(clamp((wf - d.x) / h2.x + 0.5, 0.0, 1.0), clamp((wf - d.y) / h2.y + 0.5, 0.0, 1.0)) * min(1.0, 2.5 * wf / max(lPx, 1e-3)); if (min(lS.x, lS.y) < 0.35) framed = 0.0;
  if (!tower && lS.y > 0.9) { float n = max(floor(lS.y / (grand ? 0.9 : 0.62) + 0.5), 1.0); framed = max(framed, lmLine(lQ.y * n, LM_BAR * n / lS.y, lF.y * n / lS.y)); }
  bool pal = !tower && paint.r < 0.15 && paint.g > 1.1 * paint.b && lS.y > 1.0;   // a palace's windows (paris_louvre_rich.hpp GL): pale joinery of small panes, linen blinds against the sun
  if (pal) { float n = floor(lS.x / 0.52 + 0.5), r = floor(lS.y / 0.66 + 0.5); framed = max(framed, max(lmLine(lQ.x * n, LM_BAR * 1.2 * n / lS.x, lF.x * n / lS.x), lmLine(lQ.y * r, LM_BAR * 1.2 * r / lS.y, lF.y * r / lS.y))); }
  vec2 room_ = tower ? vec2(floor(mid.x / 4.2 + hash2(vec2(floor(mid.y / 1.7 + 0.5), 2.0))), floor(mid.y / 1.7 + 0.5)) : floor(mid / vec2(2.2, 3.4) + 0.5);   // (a tower's room is a few panes wide)
  float key = hash2(room_ + floor(lN.xz * 5.0) * 7.0), k2 = fract(key * 17.3), k3 = fract(key * 91.7);
  frame = tower || grand ? vec3(LM_FRAME_DARK) : vec3(tagged ? LM_FRAME_MID : LM_FRAME_PALE) * vec3(1.0, 0.98, 0.93) * (0.8 + 0.25 * k3); if (pal) frame = LM_PALACE_FRAME;
  // inside by day: the dark of a room, now and then a curtain at the sides or a blind part way down
  vec3 amb = tr_ambient(vWorld, lN), room = (tower ? tr_lin(paint) * 0.10 + 0.012 : vec3(0.030, 0.026, 0.022)) * amb; float cloth = 0.0;
  if (key < (tower ? LM_BLIND : LM_CURTAIN)) { if (tower) cloth = smoothstep(-0.02, 0.02, q.y - (0.35 + 0.6 * k2)) * 0.4; else if (!grand) { float w = 0.12 + 0.22 * k2; cloth = (1.0 - smoothstep(w - 0.03, w, min(lQ.x, 1.0 - lQ.x))) * (0.82 + 0.18 * sin(lQ.x * lS.x * 46.0) * lmFar(0.14, 0.2, 0.7)); } }
  if (pal) cloth = smoothstep(-0.01, 0.01, lQ.y - 1.0 + (key < 0.62 ? 0.25 + 0.75 * k2 : 0.0)) * (0.9 + 0.1 * k3);
  vec3 inside = room + cloth * vec3(0.42, 0.40, 0.35) * amb * 0.55;
  float fl_ = hash2(vec2(room_.y, floor(lN.x * 5.0) + 3.7)), late_ = tower ? (fl_ > 1.0 - LM_WHOLE ? 0.94 : fl_ < LM_HOME ? 0.04 : LM_LIT_TOWER * mix(0.5, 2.0, fract(fl_ * 7.7))) : (grand || pal ? LM_LIT : LM_LIT_BLOCK) * mix(0.5, 1.9, fl_), lit = step(1.0 - late_, k3) * night_; if (tower && abs(lUp) > 0.2) { lit = 0.0; inside += night_ * vec3(1.0, 0.74, 0.44) * LM_ROOF_GLOW * exp(-max(vWorld.y - tr_ground(vWorld.xz, vWorld.y - 6.0), 0.0) / 9.0); }   // a glass roof glows from the hall below it
  if (lit > 0.0) { vec2 half_ = tower ? vec2(2.1, max(sz.y, 2.6) * 0.5) : vec2(1.9, max(lS.y * 0.5 + 0.45, 1.4)), at = tower ? vec2((room_.x + 0.5 - hash2(vec2(room_.y, 2.0))) * 4.2, mid.y) : lC; inside += lit * lmRoom(v, lP - at, half_, key) * mix(tr_warm(tower ? 0.40 + 0.49 * k2 : k2 * 0.86), vec3(1.0, 0.76, 0.48), tower ? 0.12 : 0.45) * LM_LIT_POWER * (0.45 + 0.75 * fract(key * 37.1)) * (0.8 + 0.6 * cloth); }
  float shade_ = 1.0 - 0.55 * (1.0 - smoothstep(0.0, LM_REVEAL * 2.0, (1.0 - lQ.y) * lS.y)) - 0.25 * (1.0 - smoothstep(0.0, LM_REVEAL, o.x)); if (tower) shade_ = 1.0; inside *= shade_;
  vec3 np = normalize(lN + (vec3(hash2(cell + mid), hash2(cell + mid + 3.0), hash2(cell + mid + 6.0)) - 0.5) * (tower ? 0.010 : 0.012)), tint = mix(vec3(1.0), paint / max(max(paint.r, max(paint.g, paint.b)), 0.05), tower ? 0.55 : 0.1);
  frame *= shade_; return tr_window(vWorld, lN, np, v, inside, tint, tower ? mix(LM_GLASS_F0, LM_GLASS_COAT, smoothstep(0.2, 0.6, lum)) : LM_GLASS_F0, vec4(amb, 0.0), 1.0);
}

// the floodlights: from the ground up, a lamp every few metres. grand: a monument's stone
float lmFlood(bool grand, float side) {
  float h_ = vWorld.y - tr_ground(vWorld.xz + lN.xz * 1.5, vWorld.y - 12.0), up = exp(-max(h_, 0.0) / LM_FLOOD_REACH), beam = 1.0 - 0.35 * up * (0.5 - 0.5 * cos(lP.x * 6.2832 / 5.5)); return (grand ? 1.0 : LM_FLOOD_PLAIN) * LM_FLOOD * mix(LM_FLOOD_TOP, 1.0, up) * beam * side;
}
void lmFlat(inout TrMat m, inout vec2 lean, vec3 gx, vec3 gy) { vec3 c = m.alb; m.rough = 0.9; lmScan(5, 1.6, LM_FLAT_SCAN, 0.4, 0.1, vec2(0.0), gx, gy, c, lean, m.rough); m.alb = lmWeather(c, 0.8, 0.0); }   // dark and level: a deck's asphalt, a flat roof's felt
// what a face is: 0 leave it, 1 done (m and lean are set), 2 a pane of clear glass, 3 a tower's. sid: the builder's surface id; paint: its colour as painted
// a carrier of geo/landmarks/relief.hpp: the ornament's shape first, then the wall it is cut from
float lmHigh = 0.0, lmDirt = 0.0;
void lmRelief(int k, vec3 v, inout TrMat m, inout vec2 lean) {
  vec2 S = lS, p = lQ * lS; vec3 l = vec3(dot(tr_sunDir, lT), dot(tr_sunDir, lB), dot(tr_sunDir, lN)); WrOut o = wr_look(k, k == 4 ? vec2(lP.x, p.y) : p, S, vec3(dot(v, lT), dot(v, lB), max(dot(v, lN), 0.02)), l, lPx);
  lP += o.shift; lean += o.lean; tr_selfSun = o.sun; m.ao *= o.ao; lmHigh = smoothstep(0.004, 0.016, o.high); lmDirt = o.dirt; lS = vec2(9.0, 90.0); lQ = vec2(0.5);
}
// a door (relief.hpp DOOR): one or two leaves of three panels back in the wall, a light over them when it is tall, glass behind iron in some; paint, knob, letter plate, a stone step. The quad is the opening
const float LM_DOOR_DEEP = 0.26;     // how far it lies back, m
const float LM_DOOR_STILE = 0.115;   // the frame round the panels, the moulding's width, how far it leans
const float LM_DOOR_MOULD = 0.035;
const float LM_DOOR_LEAN = 0.75;
const float LM_DOOR_GLASS = 0.38;    // the share of doors with glass in their upper panels
float lmIn(vec2 p, vec2 a, vec2 b) { vec2 d = min(p - a, b - p); return min(d.x, d.y); }   // metres inside a box, less than 0 outside
void lmDoor(vec3 v, vec3 gx, vec3 gy, inout TrMat m, inout vec2 lean) {
  vec2 S = lS, p0 = lQ * lS; float e = max(0.004, 0.6 * lPx), vn = max(dot(v, lN), 0.12), deep = min(LM_DOOR_DEEP, 0.22 * S.x), step_ = S.y > 2.3 ? 0.15 : 0.05; vec2 to = -vec2(dot(v, lT), dot(v, lB)) / vn * deep, p = p0 + to;
  float seed = hash2(floor(lC * 1.7) + floor(lN.xz * 5.0)), s2 = fract(seed * 37.3);
  if (p.x < 0.0 || p.x > S.x || p.y > S.y || p0.y < step_ || p.y < step_) {   // the jamb, the head, the step
    bool foot = p0.y < step_ || p.y < step_; m.alb = foot ? vec3(0.27, 0.26, 0.24) : vec3(0.36, 0.33, 0.27) * (p.y > S.y ? 0.55 : 0.85); m.rough = 0.85; vec2 l0 = vec2(0.0); lmScan(2, 1.2, 0.5, 0.5, 0.15, vec2(seed), gx, gy, m.alb, l0, m.rough); lean += l0; if (!foot) m.ao *= 0.75; else if (p0.y >= step_) m.alb *= 0.8; else m.alb *= 1.0 - 0.35 * smoothstep(step_ - 0.02, step_ - 0.05, p0.y); return; }
  float ln = dot(tr_sunDir, lN); if (ln > 0.02) { vec2 q = p + vec2(dot(tr_sunDir, lT), dot(tr_sunDir, lB)) / max(ln, 0.1) * deep; tr_selfSun = smoothstep(-0.01, 0.03, lmIn(q, vec2(0.0, -9.0), S)); }
  m.ao *= mix(0.55, 1.0, smoothstep(0.0, 0.22, min(min(p.x, S.x - p.x), S.y - p.y)));
  p.y -= step_; float H = S.y - step_, top = H > 2.75 ? (S.x > 2.4 ? 0.74 * H : min(2.4, 0.80 * H)) : H; vec3 paint = max(m.alb, vec3(0.012)); m.rough = 0.42; m.f0 = 0.045; vec2 l1 = vec2(0.0); float glass = 0.0, dark = 0.0;
  bool two = S.x > 1.25; float W = two ? 0.5 * S.x : S.x, x = two && p.x > W ? S.x - p.x : p.x, side = two && p.x > W ? -1.0 : 1.0;   // x: from the hinge
  if (p.y > top) {   // the light over the door: a rail, then panes
    float n = max(floor(S.x / 0.45 + 0.5), 1.0), w = S.x / n, a = min(lmIn(p, vec2(0.07, top + 0.09), vec2(S.x - 0.07, H - 0.06)), abs(fract(p.x / w + 0.0) * w - 0.0)); a = min(a, w - fract(p.x / w) * w); glass = smoothstep(0.012 - e, 0.012 + e, a); dark = 0.5 * (1.0 - smoothstep(0.0, 0.02 + e, abs(p.y - top)));
  } else {
    bool pane = seed < LM_DOOR_GLASS && S.x < 2.4; float d = -1.0, field = 0.0; vec2 dir = vec2(0.0);
    for (int i = 0; i < 3; i++) { vec2 a = vec2(LM_DOOR_STILE, top * (i == 0 ? 0.085 : i == 1 ? 0.345 : 0.50)), b = vec2(W - LM_DOOR_STILE, top * (i == 0 ? 0.30 : i == 1 ? 0.455 : 0.945)); vec2 q = vec2(x, p.y); float k = lmIn(q, a, b); if (k > d) { d = k; field = float(i); vec2 c = min(q - a, b - q); dir = c.x < c.y ? vec2(q.x - a.x < b.x - q.x ? 1.0 : -1.0, 0.0) : vec2(0.0, q.y - a.y < b.y - q.y ? 1.0 : -1.0); } }
    if (pane && field > 1.5) { glass = smoothstep(0.02 - e, 0.02 + e, d); float g = abs(fract(x / 0.105) - 0.5) * 0.105, ring = abs(length(vec2(x - 0.5 * W, p.y - 0.72 * top)) - 0.15); float bar = max(1.0 - smoothstep(0.008 - e, 0.008 + e, min(g, ring)), 1.0 - smoothstep(0.01 - e, 0.01 + e, abs(abs(p.y - 0.72 * top) - 0.155))) * min(1.0, 0.02 / e); glass *= 1.0 - bar; if (bar > 0.5 && d > 0.02) paint = vec3(0.02); }
    float in_ = smoothstep(-e, e, d) * (1.0 - smoothstep(LM_DOOR_MOULD - e, LM_DOOR_MOULD + e, d)), raise = smoothstep(0.075 - e, 0.075 + e, d) * (1.0 - smoothstep(0.115 - e, 0.115 + e, d)), near_ = clamp(1.6 - e / 0.02, 0.0, 1.0); l1 = dir * (in_ - 0.6 * raise) * LM_DOOR_LEAN * near_ * vec2(side, 1.0);
    dark = max(0.55 * (1.0 - smoothstep(0.0, 0.007 + e, abs(d))), 0.35 * (1.0 - smoothstep(0.0, 0.006 + e, abs(d - LM_DOOR_MOULD)))); if (two) dark = max(dark, 0.8 * (1.0 - smoothstep(0.004, 0.008 + e, W - x))); dark = max(dark, 0.8 * (1.0 - smoothstep(0.006, 0.012 + e, p.y)));
    vec2 kn = vec2(x - (W - 0.058), p.y - 1.02); float brass = 1.0 - smoothstep(0.030 - e, 0.030 + e, length(kn)); if (side > 0.0) brass = max(brass, smoothstep(-e, e, lmIn(vec2(x, p.y), vec2(0.5 * W - 0.13, 1.10), vec2(0.5 * W + 0.13, 1.155)))); if (top > 2.6 && S.x > 2.4) brass = max(brass, 1.0 - smoothstep(0.018, 0.018 + e, abs(length(vec2(x - 0.5 * W, p.y - 1.45)) - 0.09)));
    if (brass > 0.5) { m.alb = vec3(0.62, 0.44, 0.19); m.metal = 1.0; m.rough = 0.28; lean += kn * 12.0 * vec2(side, 1.0) * step(length(kn), 0.04); return; }
  }
  if (glass > 0.5) { m.alb = vec3(0.022, 0.021, 0.020); m.rough = 0.10; m.f0 = 0.05; m.alb += vec3(0.16, 0.15, 0.13) * step(0.45, s2) * (0.7 + 0.3 * sin(p.x * 60.0)) * (p.y > top ? 0.0 : 1.0); return; }   // some with a net curtain behind
  m.alb = paint * (1.0 - dark); vec2 l2 = vec2(0.0); lmScan(M_WOOD_PAINT, 1.1, 0.35, 0.35, 0.2, vec2(seed, s2), gx, gy, m.alb, l2, m.rough); m.alb *= 1.0 - 0.45 * (1.0 - smoothstep(0.0, 0.35, p.y)) * (0.4 + 0.6 * vnoise(p * 9.0)); lean += l1 + l2;
}
#include "./blank-wall.gdshaderinc"   // big walls without windows
int lmLook(float sid, vec3 paint, bool monument, bool stony, vec3 gx, vec3 gy, inout TrMat m, inout vec2 lean) {
  lLand = monument; float hi = max(paint.r, max(paint.g, paint.b)), lo = min(paint.r, min(paint.g, paint.b)), sat = (hi - lo) / max(hi, 0.01), L = dot(paint, vec3(0.3, 0.59, 0.11)), cool = paint.b / max(paint.r, 0.004); int s = int(sid + 0.5); lMoves = !monument && (s == 7 || s == 8);
  if (lWall && monument && vUV.x > 39.5 && vUV.x < 53.5) { bwWall(int((vUV.x - 39.5) * 0.5), gx, gy, m, lean); return 1; }
  if (s == 0) {
    if (!monument) return 0;
    if (stony && flood < 0.5 && (sat < 0.08 || sat > 0.4 || L < 0.3)) { lmPlaster(m, lean, gx, gy, 0.35); return 1; }   // on the quays only the parapets are stone: parasols, loungers, lamp posts, book boxes are paint
    if (paint.r > 0.6 && paint.b < 0.45 * paint.r && paint.g > 0.66 * paint.r && paint.g < 0.86 * paint.r) { lmMetal(m, lean, gx, gy, paint); return 1; }
    if (paint.g > 1.08 * paint.r && paint.g > 1.08 * paint.b && L > 0.12 && L < 0.36 && sat < 0.45) { lmMetal(m, lean, gx, gy, paint); return 1; }   // bronze is greenest in the green, a window is not
    if (cool > 1.03 && L > 0.125 && (L < 0.34 || (cool > 1.10 && L < 0.62)) && sat < 0.5 && paint.g > 0.92 * paint.r && abs(lUp) < 0.93) {   // a window, or slate, lead or iron of the same colour: the shape tells
      if (min(lS.x, lS.y) < LM_PANE_LEAST) { lmMetal(m, lean, gx, gy, paint); return 1; }
      if (abs(lUp) < LM_PANE_LEAN && !lBent) return 2;
      if (lUp > 0.0 && sat < 0.36) { if (L < 0.44) lmSlate(m, lean, gx, gy); else lmZinc(m, lean, gx, gy); return 1; }
      lmPlaster(m, lean, gx, gy, 0.7); return 1;
    }
    if (lUp > 0.93 && sat < 0.36 && L < 0.42) { lmFlat(m, lean, gx, gy); return 1; }
    if (paint.g > 1.12 * paint.r && paint.b > 0.82 * paint.g && paint.b < 1.12 * paint.g && L > 0.3 && sat > 0.12) { lmCopper(m, lean, gx, gy); return 1; }
    if (sat < 0.36 && L > 0.42 && cool < 1.03) { if (stony) lmStone(m, lean, gx, gy, L > 0.90 && sat < 0.06 ? 1.0 : 0.0, 1.0); else if (lUp > 0.93) lmConcrete(m, lean, gx, gy); else lmPlaster(m, lean, gx, gy, 0.8); return 1; }
    if (lUp > 0.2 && sat < 0.36 && L > 0.14) { if (lUp > 0.93) lmConcrete(m, lean, gx, gy); else if (L < 0.44) lmSlate(m, lean, gx, gy); else lmZinc(m, lean, gx, gy); return 1; }
    if (lUp > 0.2 && paint.r > 1.35 * paint.b && paint.g < 0.8 * paint.r && L > 0.2) { lmTile(m, lean, gx, gy); return 1; }
    if (lWall && paint.r > 1.5 * paint.b && paint.g < 0.74 * paint.r && L > 0.2 && L < 0.6 && lS.x > 2.6 && lS.y > 1.2 && sat < 0.75) { lmBrick(m, lean, gx, gy); return 1; }
    if (abs(lUp) < 0.05 && L < 0.13 && sat < 0.6 && min(lS.x, lS.y) > 0.7 && lLand && !lBent) { lmCave(m, lean); return 1; }
    if (lWall && L < 0.29 && sat < 0.3) { lmPlaster(m, lean, gx, gy, 0.6); return 1; }   // the dark inside an arch or a doorway
    if (L < 0.14) { m.rough = 0.45; lmMetal(m, lean, gx, gy, paint); return 1; }
    if (sat < 0.3) { lmConcrete(m, lean, gx, gy); return 1; }
    if (lUp > 0.93) { lmFlat(m, lean, gx, gy); return 1; }   // a painted court, a coloured deck
    lmPlaster(m, lean, gx, gy, 0.8); return 1;
  }
  if (s == 1) { lmStone(m, lean, gx, gy, L > 0.90 && sat < 0.06 ? 1.0 : 0.0, flood > 0.5 ? 1.0 : 1.35); return 1; }   // (a quay's blocks are bigger)
  if (s == 2) { lmBrick(m, lean, gx, gy); return 1; }
  if (s == 3) { lmGranite(m, lean, gx, gy, L < 0.5 ? 1.0 : 0.25); return 1; }
  if (s == 4) { lmTerracotta(m, lean, gx, gy); return 1; }
  if (s == 5) { lmConcrete(m, lean, gx, gy); return 1; }
  if (s == 6) return 3;
  if (s == 7) { if (monument && lUp > 0.25 && sat < 0.22 && L > 0.24 && L < 0.8) lmZinc(m, lean, gx, gy); else lmMetal(m, lean, gx, gy, paint); return 1; }
  if (s == 8) { lmPlaster(m, lean, gx, gy, 1.0); return 1; }
  if (s == 9) { lmCopper(m, lean, gx, gy); return 1; }
  if (s == 10) { if (sat < 0.27) lmSlate(m, lean, gx, gy); else lmTile(m, lean, gx, gy); return 1; }
  if (s == 11) { lmBoards(m, lean, gx, gy); return 1; }
  if (s == 14) { lmPlanks(m, lean, gx, gy); return 1; }
  return 0;
}
