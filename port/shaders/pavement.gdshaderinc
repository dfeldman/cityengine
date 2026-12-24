// pavement.gdshaderinc — what one walks on beside the street (road-material.gdshaderinc, PAVE; needs asphalt.gdshaderinc before it). San Francisco: poured concrete squares, each its own tone, a smooth trowelled rim, thin joints,
// a cracked one here and there. Paris: fine tar for most, and by quarters pale granite slabs with a band of small stones behind the kerb. On both: damp that crosses the joints, old chewing gum. Strengths: shader.pavement.NAME.
const float PV_SLAB = 1.52;        // m: a San Francisco square
const float PV_TONES = 0.42;       // how far one differs from the next
const float PV_JOINT = 0.016;
const float PV_CONCRETE = 0.190;   // linear
const float PV_RIM = 0.055;        // m: the trowelled border
const float PV_DAMP = 0.42;        // how dark damp is
const float PV_GUM = 0.55;         // share of 30 cm squares with a spot of gum near the places people stand
const float PV_STONES = 0.40;      // the share of Paris quarters with stone slabs
const float PV_GRANITE = 0.225;
const float PV_TAR = 1.45;         // a pavement's tar against the street's
const float PV_SPRAY = 0.10;      // the share of 8 m squares the utilities have sprayed marks on
struct PvOut { vec3 alb; float rough; vec2 lean; float tar; };
float pv_joint(float d, float w, float f) { return (1.0 - smoothstep(0.5 * w - 0.5 * f, 0.5 * w + 0.5 * f + 0.0008, abs(d))) * min(1.0, w / max(f, 1e-4)); }
// p: metres from the kerb and along (or the place in the world); f: its pixel; w2: the place
PvOut pv_look(vec2 p, vec2 f, vec2 w2, float side) {
  PvOut o; o.lean = vec2(0.0); o.rough = 0.86; o.tar = 0.0; float px = max(f.x, f.y); vec3 c; float grain = 1.0 - smoothstep(0.3, 1.0, px / 0.006), sand = tr_hash(floor(w2 / 0.006)) - 0.5, soft = tr_noise(w2 * 38.0) - 0.5, broad = tr_noise(w2 * 0.6 + 3.0) - 0.5;
#if PAVE == 1
  vec2 u = p / PV_SLAB, id = floor(u), q = (fract(u) - 0.5) * PV_SLAB; float h = tr_hash(id + side * 31.0 + 5.0), n = 1.0 - smoothstep(0.25, 0.8, px / PV_SLAB); vec2 e = 0.5 * PV_SLAB - abs(q); float rim = min(e.x, e.y);
  c = vec3(1.02, 1.0, 0.95) * PV_CONCRETE * (1.0 + PV_TONES * (h - 0.5) * n) * (1.0 + vec3(1.0, 0.1, -1.0) * 0.07 * (fract(h * 17.0) - 0.5) * n); c *= h > 0.93 ? 1.0 + 0.22 * n : h < 0.06 ? 1.0 - 0.26 * n : 1.0;
  float inner = smoothstep(PV_RIM - 0.006, PV_RIM + 0.006, rim); c *= 1.0 + sand * 0.34 * grain * mix(0.3, 1.0, inner) + 0.12 * soft + 0.16 * broad; c *= 1.0 + 0.055 * (1.0 - inner) * n; o.rough = mix(0.72, 0.88, inner);
  float j = max(pv_joint(e.x, PV_JOINT, f.x), pv_joint(e.y, PV_JOINT, f.y)); o.lean -= vec2(e.x < e.y ? sign(q.x) : 0.0, e.x < e.y ? 0.0 : sign(q.y)) * 0.55 * (1.0 - smoothstep(0.004, 0.018, rim)) * (1.0 - smoothstep(0.004, 0.02, px)) * -1.0;
  if (fract(h * 53.0) < 0.10 && px < 0.05) { float k = as_cover(as_line(w2, 0.8, h * 50.0), 0.005, px); c *= 1.0 - 0.6 * k; }
  c = mix(c, vec3(0.045, 0.043, 0.037), j * 0.80);
#else
  vec2 qc = floor(w2 / 170.0); bool stone_ = tr_hash(qc + 71.0) < PV_STONES;
  if (stone_) {
    float bandW = 0.52; vec2 b = p; b.x -= 0.02; bool band_ = p.x > 0.0 && p.x < bandW + 0.02 && abs(p.x) < 40.0; vec2 sz = band_ ? vec2(0.13, 0.13) : vec2(0.60, 0.92); float r = floor(b.x / sz.x), v = b.y / sz.y + (band_ ? 0.5 * mod(r, 2.0) : tr_hash(vec2(r, 3.0))), k = floor(v), h = tr_hash(vec2(r + (band_ ? 40.0 : 0.0), k) + side * 17.0), n = 1.0 - smoothstep(0.25, 0.9, px / sz.x);
    vec2 q = vec2((fract(b.x / sz.x) - 0.5) * sz.x, (fract(v) - 0.5) * sz.y), e = 0.5 * sz - abs(q); float rim = min(e.x, e.y), w = band_ ? 0.012 : 0.007;
    c = (fract(h * 31.0) < 0.2 ? vec3(1.07, 0.99, 0.92) : vec3(1.0, 1.0, 0.985)) * PV_GRANITE * (band_ ? 0.80 : 1.0) * (1.0 + 0.34 * (h - 0.5) * n); c *= 1.0 + 0.55 * sand * grain + 0.10 * soft + 0.14 * broad;
    float j = max(pv_joint(e.x, w, f.x), pv_joint(e.y, w, f.y)), near_ = 1.0 - smoothstep(0.004, 0.02, px); o.lean = vec2(e.x < e.y ? sign(q.x) : 0.0, e.x < e.y ? 0.0 : sign(q.y)) * (band_ ? 0.6 : 0.4) * (1.0 - smoothstep(0.003, band_ ? 0.028 : 0.012, rim)) * near_ + (vec2(h, fract(h * 7.0)) - 0.5) * 0.03 * n; c = mix(c, vec3(0.060, 0.056, 0.048), j * 0.75); o.rough = 0.80;
  } else { AsOut a = as_look(p, 0.0, px, 0.0, 0.0, 0.0, 0.0, w2 + 211.0); c = a.alb * PV_TAR; c = mix(vec3(dot(c, vec3(0.333))), c, 0.7); o.rough = a.rough; o.lean = a.lean * 0.6; o.tar = 1.0; }
#endif
  // damp and old dirt, whatever slab it lies on; gum
  float d1 = tr_noise(w2 * 0.75 + 17.0) * 0.6 + tr_noise(w2 * 2.6 + 5.0) * 0.28 + tr_noise(w2 * 9.0) * 0.12, damp = smoothstep(0.58, 0.76, d1), dirt = smoothstep(0.42, 0.72, tr_noise(w2 * 0.31 + 91.0)); c *= 1.0 - PV_DAMP * damp; o.rough -= 0.10 * damp; c = mix(c, c * vec3(0.80, 0.77, 0.71), 0.6 * dirt);
  if (px < 0.03) { vec2 k = floor(w2 / 0.31); float h = tr_hash(k + 9.0), much = PV_GUM * smoothstep(0.40, 0.75, tr_noise(w2 * 0.23 + 33.0)); if (h < much) { vec2 m_ = (k + 0.2 + 0.6 * vec2(fract(h * 77.0), fract(h * 191.0))) * 0.31; float r = 0.009 + 0.012 * fract(h * 13.7), g = 1.0 - smoothstep(r - 0.4 * px, r + 0.6 * px, length((w2 - m_) * vec2(1.0, 0.8 + 0.4 * fract(h * 41.0)))); c = mix(c, vec3(0.040, 0.039, 0.038) + (fract(h * 7.0) > 0.8 ? 0.16 : 0.0), 0.72 * g * min(1.0, 1.6 * r / px)); } }
  { vec2 k = floor(w2 / 8.0); float h = tr_hash(k + 401.0); if (h < PV_SPRAY && px < 0.06) {   // a dashed line and an arrow, green, blue, orange or white
      float a = fract(h * 313.0) * 6.2832; vec2 cs = vec2(cos(a), sin(a)), e = w2 - (k + 0.35 + 0.3 * vec2(fract(h * 77.0), fract(h * 191.0))) * 8.0, q = vec2(dot(e, cs), dot(e, vec2(-cs.y, cs.x))); q.y += 0.02 * sin(q.x * 7.0); float run = abs(q.x) < 1.6 ? abs(fract(q.x / 0.42) - 0.5) * 0.42 - 0.11 : abs(q.x) - 1.6, d = max(run, abs(q.y)), v = 1.6 - q.x; if (v > 0.0 && v < 0.24) d = min(d, abs(abs(q.y) - 0.6 * v) * 0.86);
      float s = (1.0 - smoothstep(0.010, 0.030 + px, d)) * smoothstep(0.25, 0.6, tr_noise(w2 * 26.0) + 0.25); float t = fract(h * 41.0) * 4.0; vec3 ink = t < 1.4 ? vec3(0.05, 0.36, 0.13) : t < 2.3 ? vec3(0.04, 0.15, 0.42) : t < 3.2 ? vec3(0.55, 0.16, 0.04) : vec3(0.55); c = mix(c, ink, 0.68 * s); } }
  o.alb = max(c, vec3(0.008)); return o;
}
