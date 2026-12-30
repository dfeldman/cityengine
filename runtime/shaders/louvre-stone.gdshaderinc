// louvre-stone.gdshaderinc — the Louvre's carved stone (geo/landmarks/paris_louvre_rich.hpp builds it; cartoon-material-static.gdshaderinc includes this after landmark-surface.gdshaderinc).
// A face of it is surface 1 with uv.x = -(1000 + 64 kind) + u: kind 0 ashlar, 1 rinceau, 2 swag, 3 coffer, 4 bossed and vermiculated blocks, 5 capital, 6 mouldings, 7 flutes, 8 banded rustication, 9 a smooth member, 10 a row of windows far off.
// Carved kinds (1 2 3 5 6): u v run through a module of tools/louvre-bake.py (public/traced m10 ..): its lean, its height, the light in its hollows. Near by the eye's ray and the sun's are walked through the heights, so the
// carving stands out and shades itself; where a pixel is wider than the carving is deep the smaller pictures give its mean. Others: v = metres below the ledge above (the soot hangs from there); joints, channels and flutes are drawn
// by formula, averaged over the pixel. Strengths: runtime/tune/shaders.conf, shader.louvre-stone.NAME. TUNE_paris_louvre_rich_RICH=0: the old palace, none of this.
const float LR_ALB = 0.90;          // the builders' cream against cut limestone
const float LR_DEPTH = 1.0;         // the carving's depth, against how it was carved
const float LR_SUN_STEPS = 6.0;     // places looked at toward the sun; along the eye's ray
const float LR_EYE_STEPS = 7.0;
const float LR_HOLLOW = 0.50;       // dirt left in the hollows; washed edges
const float LR_EDGE = 0.14;
const float LR_COURSE = 0.40;       // ashlar, m
const float LR_BLOCK = 1.15;
const float LR_JOINT = 0.006;
const float LR_BOSS_H = 0.52;       // bossed blocks and bands: height, length, the channel's width and depth, m
const float LR_BOSS_W = 1.30;
const float LR_CHAN = 0.055;
const float LR_CHAN_D = 0.050;
const float LR_BUTT = 0.22;         // bands: the upright joints against the channels between them
const float LR_WORM = 0.85;         // metres a picture of worm tracks covers
const float LR_MARGIN = 0.055;      // the smooth border of a vermiculated block, m
const float LR_FILLET = 0.13;       // half the ridge between two flutes, in flutes
const float LR_SOOT = 0.52;         // black under ledges, and how far down it hangs, m
const float LR_SOOT_H = 1.0;
const float LR_RUNS = 0.22;         // the long thin runs below it
const float LR_TOPS = 0.42;         // crust on what lies open to the rain
const float LR_LAMP_LEAST = 0.22;    // by night: what the lamps do not reach
const vec3 LR_PANE = vec3(0.110, 0.115, 0.115);   // the mean of a window: glass, joinery, blinds
const vec3 LR_BLACK = vec3(0.098, 0.070, 0.044);   // the court's dirt is brown
const float LR_UMBER = 0.62;         // how far the stone browns right under a ledge
const float LR_WASH = 0.45;          // how pale the rain leaves what lies open

vec3 lr_u = vec3(0.0), lr_v = vec3(0.0); float lr_h = 1.0;   // the module's two ways in the world, metres; the height met (0..1)
vec2 lr_walk(float layer, vec2 uv, vec2 ux, vec2 uy, vec3 v, vec3 n, float deep, float near_, inout float sun) {
  float lu = max(length(lr_u), 1e-4), lv = max(length(lr_v), 1e-4); vec3 tu = lr_u / lu, tv = lr_v / lv; float vn = max(dot(v, n), 0.28); vec2 go = -vec2(dot(v, tu) / lu, dot(v, tv) / lv) * deep / vn, q = uv; float h = textureGrad(tr_matN, vec3(uv, layer), ux, uy).b;
  if (near_ > 0.01) {
    float t0 = 0.0, h0 = h, t = 0.0; go *= near_;
    for (float i = 1.0; i <= LR_EYE_STEPS; i += 1.0) { if (1.0 - h <= t) break; t0 = t; h0 = h; t = i / LR_EYE_STEPS; h = textureGrad(tr_matN, vec3(uv + go * t, layer), ux, uy).b; }
    float a = max(1.0 - h0 - t0, 0.0), b = max(t - 1.0 + h, 0.0), k = mix(t0, t, a / max(a + b, 1e-4)); q = uv + go * k; h = 1.0 - k;
    float ln = dot(tr_sunDir, n); if (ln > 0.0) {
      vec2 to = vec2(dot(tr_sunDir, tu) / lu, dot(tr_sunDir, tv) / lv) * deep / max(ln, 0.12); float dark = 0.0;
      for (float i = 1.0; i <= LR_SUN_STEPS; i += 1.0) { float s = (i - 0.4) / LR_SUN_STEPS * (1.0 - h); dark = max(dark, (textureGrad(tr_matN, vec3(q + to * s, layer), ux, uy).b - h - s) * (1.2 - 0.5 * i / LR_SUN_STEPS)); }
      sun *= 1.0 - near_ * smoothstep(0.03, 0.16, dark);
    }
  }
  lr_h = h; return q;
}
// soot from the ledge above (d metres up), long runs, crust on what lies flat, the foot's splashes
vec3 lr_weather(vec3 c, float d, float much) {
  float g = dot(c, vec3(0.333)), fine = lmFar(0.25, 0.3, 1.2), a = vnoise(vec2(lP.x * 2.3, lP.y * 0.16 + 3.0)), b = mix(0.5, vnoise(vec2(lP.x * 7.0, lP.y * 0.30)), fine), broad = vnoise(lP / vec2(4.3, 6.1) + 7.0);
  c *= 1.0 + 0.16 * (broad - 0.5) + 0.07 * (vnoise(lP / vec2(0.9, 0.35)) - 0.5) * lmFar(0.5, 0.3, 1.0);
  if (lWall) {
    c *= mix(vec3(1.0), vec3(0.60, 0.47, 0.34), LR_UMBER * exp(-max(d, 0.0) / 0.55) * (0.6 + 0.8 * a));
    float hang = exp(-max(d, 0.0) / (LR_SOOT_H * (0.35 + 1.3 * a))), soot = hang * smoothstep(0.12, 0.62, 0.6 * a + 0.5 * b), run = exp(-max(d, 0.0) / 4.5) * smoothstep(0.52, 0.86, 0.5 * a + 0.6 * b);
    c = mix(c, LR_BLACK, clamp(LR_SOOT * soot + LR_RUNS * run, 0.0, 0.85) * much); c *= 1.0 + 0.07 * smoothstep(0.55, 0.8, vnoise(vec2(lP.x * 1.1 + 40.0, lP.y * 0.22)));
    if (vDepth < 140.0) { float h_ = vWorld.y - tr_ground(vWorld.xz + lN.xz * 1.2, vWorld.y - 99.0); if (h_ > -1.0) c *= 1.0 - WR_FOOTDIRT * (1.0 - smoothstep(0.0, WR_FOOT_H * (0.5 + 0.9 * vnoise(vec2(lP.x * 1.4, 2.0))), h_)); }
  } else if (lUp < -0.3) c *= 1.0 - LM_UNDER; else { c = mix(c, vec3(1.16, 1.10, 1.00) * dot(c, vec3(0.45, 0.40, 0.15)), LR_WASH); c = mix(c, LR_BLACK * 1.4, 0.5 * LR_TOPS * much * smoothstep(0.35, 0.8, vnoise(lP * 1.3) * 0.6 + b * 0.4)); }
  return c;
}
void lr_look(vec3 paint, vec3 n, vec3 v, vec3 gx, vec3 gy, vec2 ux, vec2 uy, inout TrMat m, inout vec2 lean) {
  float k = floor((-vUV.x - 1000.0 + 32.0) / 64.0), ledge = 30.0, much = 1.0, sun = 1.0, ao = 1.0; vec2 uv = vec2(vUV.x + 1000.0 + 64.0 * k, vUV.y), off = vec2(0.0); float own_ = 0.0; vec3 c = tr_lin(paint) * LR_ALB; m.rough = 0.86; lLand = true;
  float ln = max(dot(tr_sunDir, n), 0.05); vec2 to = vec2(dot(tr_sunDir, lT), dot(tr_sunDir, lB)) / ln;   // how far aside a shadow falls for a metre of depth
  if ((k > 0.5 && k < 3.5) || (k > 4.5 && k < 6.5)) {   // carved
    float det = ux.x * uy.y - uy.x * ux.y; det = abs(det) < 1e-16 ? 1e-16 : det; lr_u = (gx * uy.y - gy * ux.y) / det; lr_v = (gy * ux.x - gx * uy.x) / det; float layer = k < 3.5 ? 9.0 + k : 9.0 + k; float D = k < 1.5 ? 0.170 : k < 2.5 ? 0.198 : k < 3.5 ? 0.268 : k < 5.5 ? 0.224 : 0.202;
    float deep = D * LR_DEPTH * length(lr_v), near_ = 1.0 - smoothstep(0.14, 0.42, lPx / max(deep, 1e-3)); vec2 q = lr_walk(layer, uv, ux, uy, v, n, deep, near_, sun); vec3 N = textureGrad(tr_matN, vec3(q, layer), ux, uy).rgb, C = textureGrad(tr_matC, vec3(q, layer), ux, uy).rgb;
    vec2 s = (N.xy - 0.502) * 2.0 * LR_DEPTH; vec3 w = normalize(lr_u) * s.x + normalize(lr_v) * s.y; lean = vec2(dot(w, lT), dot(w, lB)); ao = C.r; c *= 1.0 + LR_EDGE * (C.g - 0.5) * 2.0 * near_; c = mix(c, LR_BLACK, LR_HOLLOW * (1.0 - ao)); sun *= mix(0.55 + 0.45 * ao, 1.0, near_); much = 0.55; ledge = 1.2;
  } else if (k > 6.5 && k < 7.5) {   // flutes: u counts them, v runs down from the capital
    float f = abs(ux.x) + abs(uy.x), x = fract(uv.x) - 0.5, r = 0.5 - LR_FILLET, t = x / r, in_ = 1.0 - smoothstep(1.0 - f, 1.0 + f, abs(t)), near_ = 1.0 - smoothstep(0.25, 0.8, f), sink = sqrt(max(1.0 - t * t, 0.0)); float det = ux.x * uy.y - uy.x * ux.y; det = abs(det) < 1e-16 ? 1e-16 : det; vec3 U = normalize((gx * uy.y - gy * ux.y) / det);
    vec3 w = -U * t * 0.95 * in_ * near_; lean = vec2(dot(w, lT), dot(w, lB)); float lip = abs(t + sink * dot(tr_sunDir, U) / ln); sun = mix(0.80, 1.0 - in_ * smoothstep(0.92, 1.12, lip), near_); ao = mix(0.86, 1.0 - 0.42 * in_ * sink, near_); ledge = uv.y; much = 0.6; c = mix(c, LR_BLACK, 0.16 * in_ * sink * near_);
  } else if (k > 3.5 && (k < 4.5 || (k > 7.5 && k < 8.5))) {   // bossed blocks (with worm tracks) and bands
    bool worm = k < 4.5; vec2 sz = vec2(LR_BOSS_W, LR_BOSS_H); LmB b = lmBlocks(sz, 0.5, worm ? 0.0 : 0.25, LR_CHAN, LR_CHAN * 0.5 + 0.030); if (!worm) { b.joint = max(b.joint * LR_BUTT, lmLine(lP.y / sz.y, LR_CHAN / sz.y, lF.y / sz.y)); b.lean.x *= LR_BUTT; } float y = b.at.y > 0.5 * sz.y ? b.at.y - sz.y : b.at.y, up = 0.5 * LR_CHAN - y, sh = LR_CHAN_D * max(to.y, 0.0), fy = max(lF.y, 0.004);
    float cy = lmLine(lP.y / sz.y, LR_CHAN / sz.y, lF.y / sz.y), far_ = clamp(sh / LR_CHAN, 0.0, 1.0), near_ = 1.0 - smoothstep(0.3, 1.0, lPx / LR_CHAN); sun = 1.0 - b.joint * mix(far_, 1.0 - smoothstep(-fy, fy, up - sh), near_ * step(0.02, cy)); ao = 1.0 - 0.48 * b.joint; lean = b.lean * 0.62; c = mix(c, LR_BLACK, 0.28 * b.joint);
    float r = hash2(b.cell + 7.3), kf = lmFar(LR_BOSS_H, 0.35, 1.1); off = vec2(r, hash2(b.cell + 1.9)) * kf; c *= 1.0 + 0.11 * (r - 0.5) * kf; ledge = uv.y;
    if (worm) { vec2 e = min(b.at, sz - b.at) - 0.5 * LR_CHAN; float in_ = smoothstep(LR_MARGIN - 0.006, LR_MARGIN + 0.006, min(e.x, e.y)) * lmFar(LR_MARGIN * 2.0, 0.4, 1.2) + 0.85 * (1.0 - lmFar(LR_MARGIN * 2.0, 0.4, 1.2)) * (1.0 - b.joint);
      vec2 wx = vec2(dot(gx, lT), dot(gx, lB)) / LR_WORM, wy = vec2(dot(gy, lT), dot(gy, lB)) / LR_WORM, wu = lP / LR_WORM + floor(off * 8.0) * 0.37; lr_u = lT * LR_WORM; lr_v = lB * LR_WORM; float d2 = 0.039 * LR_WORM * LR_DEPTH, s2 = 1.0; vec2 q = lr_walk(13.0, wu, wx, wy, v, n, d2, (1.0 - smoothstep(0.14, 0.42, lPx / d2)) * step(0.5, in_), s2);
      vec3 N = textureGrad(tr_matN, vec3(q, 13.0), wx, wy).rgb, C = textureGrad(tr_matC, vec3(q, 13.0), wx, wy).rgb; lean += (N.xy - 0.502) * 2.0 * in_; float a2 = mix(1.0, C.r, in_); ao *= a2; sun *= mix(1.0, s2, in_); c = mix(c, LR_BLACK, LR_HOLLOW * (1.0 - a2) + 0.06 * in_); }
  } else if (k < 0.5) {   // ashlar
    LmB b = lmBlocks(vec2(LR_BLOCK, LR_COURSE), 0.5, 0.40, LR_JOINT, 0.016); float r = hash2(b.cell + 7.3), kf = lmFar(LR_COURSE, 0.35, 1.1); off = vec2(r, hash2(b.cell + 1.9)) * kf; c *= 1.0 + 0.10 * (r - 0.5) * kf; c *= 1.0 + vec3(1.0, 0.1, -1.0) * 0.06 * (hash2(b.cell * 1.7 + 3.1) - 0.5) * kf;
    TrGround g = tr_blocks(M_LIME_WORN, vec2(LR_BLOCK, LR_COURSE), 1, LR_JOINT * 1.6, lP, vec2(dot(gx, lT), dot(gx, lB)), vec2(dot(gy, lT), dot(gy, lB)), 0.0); c = c * mix(vec3(1.0), g.rel, LM_BLOCK_MARKS); c = mix(c, g.own, g.bare * 0.6); b.joint = 0.0; own_ = 1.0;   // the same scanned blocks as every stone house
    lean = g.lean; ao = 1.0 - 0.4 * b.joint; ledge = uv.y;
  } else if (k > 9.5) {   // far off: a row of windows, u counts them, v = the glass's share of the bay
    float f = max(abs(ux.x) + abs(uy.x), 1e-4), x = abs(fract(uv.x) - 0.5); c = mix(c, LR_PANE, mix(clamp((uv.y * 0.5 - x) / f + 0.5, 0.0, 1.0), uv.y, smoothstep(0.4, 0.9, f))); ledge = 3.0;
  } else { ledge = uv.y; much = 0.8; }
  float ro = m.rough; if (own_ < 0.5) lmLay(M_LIME_WORN, 0.7, 0.6, 0.0, gx, gy, c, lean, ro); m.rough = max(ro, 0.7);
  m.alb = lr_weather(c, ledge, much); m.ao = ao; tr_selfSun = sun;
}
// the floodlights stand at the wall's foot: what leans down is bright, what lies on top of a moulding or deep in the carving is dark. 1 on a plain wall
float lr_lamps(vec3 n, vec3 nb, float ao) { vec2 h = n.xz / max(length(n.xz), 1e-3) * 0.62; if (abs(n.y) > 0.9) h *= 0.0; float d = dot(nb, vec3(h.x, -0.78, h.y)) / 0.62; return ao * ao * mix(LR_LAMP_LEAST, 1.0, clamp(d, 0.0, 1.35)); }
