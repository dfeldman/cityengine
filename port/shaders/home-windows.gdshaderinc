// home-windows.gdshaderinc — PORT-ONLY: what hangs in a home's window: nets, drapes, venetian and roller blinds, inside shutters, a sheet or a flag, and now and then a plant, a cat or
// a lamp on the sill. The window's number says which (geo/home_windows.hpp: HOME_FIRST + style * 3 + variant). Nothing here is a light of its own: the caller gives the colour to
// tr_room / tr_window (traced.gdshaderinc, "rooms behind glass"). FACADE_DETAIL 1 (LOW, phones): plain shapes, no slats, folds or things on the sill.
const float HW_FIRST = 24.0;
const float HW_SHUT = 0.6;       // of the drapes and blinds, those pulled to after dark
const float HW_DAY = 1.30;       // cloth by day, x a sheet of paper on the pane (tr_sheet)
const float HW_ROOM = 0.95;     // the room seen past the cloth by day, x its paint
const float HW_LIT = 0.42;       // of the home windows, those with a light on after dark
const float HW_TV = 0.06;        // ... with only a television
const float HW_GLOW = 0.80;      // how much of a lamp's light the cloth passes on, x its own share
const float HW_OPEN = 0.55;      // a lit room seen past the cloth, x the usual
const float HW_SILL = 0.24;      // the share of windows with something on the sill
bool homeWindow() { float w = windowNo(); return w > HW_FIRST - 0.5 && w < HW_FIRST + 23.5; }
vec3 hwCloth(float h) { return h < 0.3 ? vec3(0.74, 0.69, 0.60) : h < 0.5 ? vec3(0.60, 0.52, 0.42) : h < 0.64 ? vec3(0.46, 0.17, 0.15) : h < 0.78 ? vec3(0.28, 0.35, 0.45) : h < 0.9 ? vec3(0.33, 0.39, 0.28) : vec3(0.62, 0.44, 0.20); }
// q: 0..1 across the opening and DOWN it; m: its size in metres; r: the window's own dice; h: the flat's (its colours); fw: a pixel in metres. rgb: the stuff, a: how much it hides; through: what it lets through of a lamp behind
vec4 homeDress(vec2 q, vec2 m, float r, float h, float fw, float night, out float through) {
  float no = floor(windowNo() - HW_FIRST + 0.5), st = floor(no / 3.0 + 0.01), va = no - 3.0 * st, r2 = fract(r * 13.7), r3 = fract(r * 31.1); bool shut = night > 0.5 && fract(r * 5.3) < HW_SHUT;
  vec3 c = vec3(0.90, 0.88, 0.83) * (0.94 + 0.10 * h); float cov = 0.0; through = 0.62; float ex = min(q.x, 1.0 - q.x), soft = max(0.012, fw / max(m.x, 0.3));
  if (st < 2.5) {   // nets and drapes
    if (st < 1.5) cov = st < 0.5 && va > 1.5 && !shut ? 0.86 * smoothstep(0.42, 0.44, q.y) : 0.84;   // (a third of the plain nets: a cafe curtain on a rail across the middle)
    float fold = 0.0;
#if FACADE_DETAIL > 1
    fold = sin((q.x * m.x + 0.012 * sin(q.y * 5.0 + r * 40.0)) * 62.0 + r * 30.0) * (1.0 - smoothstep(0.02, 0.05, fw));
    if (cov > 0.0) { cov *= 0.95 + 0.07 * fold; c *= 0.93 + 0.07 * fold; if (st < 0.5 && va > 1.5) c *= 1.0 - 0.35 * (1.0 - smoothstep(0.0, 0.012 + fw, abs(q.y - 0.43) * m.y)); }
#endif
    if (st > 0.5) {
      float w = shut ? 0.52 : 0.13 + 0.09 * va + 0.06 * r2; float e = st > 1.5 && r3 < 0.35 ? (r2 < 0.5 ? q.x : 1.0 - q.x) * 0.62 : ex; w *= 1.0 - 0.16 * sin(clamp(q.y * 1.35, 0.0, 1.0) * 3.1416) * (shut ? 0.0 : 1.0);
      float d = 1.0 - smoothstep(w - soft, w + soft, e); c = mix(c, hwCloth(h) * (0.88 + 0.14 * fold), d); cov = mix(cov, 0.99, d); through = mix(through, 0.30, d);
    }
  } else if (st < 3.5) {   // venetian blinds
    float down = shut ? 1.0 : 0.45 + 0.275 * va; cov = step(q.y, down) * 0.93; c = h < 0.6 ? vec3(0.80, 0.79, 0.74) : h < 0.8 ? vec3(0.42, 0.28, 0.17) : vec3(0.52, 0.53, 0.53); through = 0.30;
#if FACADE_DETAIL > 1
    float s = fract(q.y * m.y / 0.05), k = 1.0 - smoothstep(0.012, 0.028, fw), gap = smoothstep(0.80, 0.86, s) * k; c *= mix(0.90, 0.72 + 0.36 * (1.0 - s), k); cov *= 1.0 - gap * (shut ? 0.35 : 0.75);
    c *= 1.0 - 0.4 * k * step(abs(ex - 0.2) * m.x, 0.006 + fw * 0.4);   // (the tapes)
#endif
    if (down - q.y < 0.035 / max(m.y, 0.3) && q.y < down) { cov = 1.0; c *= 0.8; }
  } else if (st < 4.5) {   // a roller blind
    float down = shut ? 0.97 : 0.24 + 0.24 * va + 0.10 * r2; cov = step(q.y, down); c = h < 0.55 ? vec3(0.78, 0.75, 0.67) : h < 0.75 ? vec3(0.66, 0.57, 0.42) : h < 0.9 ? vec3(0.45, 0.50, 0.50) : vec3(0.36, 0.42, 0.32); through = 0.42;
    float edge = (down - q.y) * m.y; c *= edge < 0.035 ? 0.78 : 0.94 + 0.06 * q.y;
  } else if (st < 5.5) {   // inside shutters: two or four leaves, the lower half, folded back or closed
    float n = m.x > 1.1 ? 4.0 : 2.0, fx = fract(q.x * n), lf = min(fx, 1.0 - fx) * m.x / n; bool shown = shut || (va < 0.5 ? q.y > 0.48 : va < 1.5 ? ex < 0.25 : true); cov = shown ? 1.0 : 0.0; c = h < 0.72 ? vec3(0.76, 0.74, 0.69) : vec3(0.36, 0.23, 0.14); through = 0.03;
    c *= lf < 0.006 + 0.3 * fw ? 0.45 : 1.0;
#if FACADE_DETAIL > 1
    float inn = step(0.05, lf) * step(0.06, fract(q.y * 2.0) * m.y * 0.5) * step(0.06, (1.0 - fract(q.y * 2.0)) * m.y * 0.5), s = fract(q.y * m.y / 0.045), k = 1.0 - smoothstep(0.010, 0.026, fw);
    c *= 1.0 - inn * mix(0.16, 0.45 * smoothstep(0.45, 1.0, s), k); through += inn * k * 0.16 * step(0.86, s);
#endif
  } else if (st < 6.5) {
    if (va < 0.5) { float sag = 0.03 + 0.05 * sin(q.x * 3.1416) * r2; cov = step(sag, q.y); c = h < 0.6 ? vec3(0.70, 0.70, 0.68) : vec3(0.48, 0.55, 0.64); c *= 0.90 + 0.10 * sin(q.x * 9.0 + 4.0 * q.y + r * 9.0); through = 0.45; }   // a bed sheet on nails
    else if (va < 1.5) {   // a flag: six colours, or a plain cross
      float y = (q.y - 0.10) / 0.62; cov = step(0.0, y) * step(y, 1.0); float s = floor(y * 6.0); through = 0.40;
      c = h < 0.6 ? (s < 0.5 ? vec3(0.62, 0.10, 0.10) : s < 1.5 ? vec3(0.72, 0.34, 0.07) : s < 2.5 ? vec3(0.74, 0.64, 0.12) : s < 3.5 ? vec3(0.10, 0.38, 0.16) : s < 4.5 ? vec3(0.10, 0.20, 0.50) : vec3(0.32, 0.12, 0.40)) : (abs(q.x - 0.36) < 0.07 || abs(y - 0.5) < 0.11 ? vec3(0.76, 0.72, 0.62) : vec3(0.16, 0.30, 0.42));
    }
  }
#if FACADE_DETAIL > 1
  float it = fract(r * 43.7);
  if (fw < 0.03 && (it < HW_SILL && (st < 2.5 || st > 6.5) || st > 5.5 && st < 6.5 && va > 1.5)) {   // on the sill, before the cloth
    float kind = st > 5.5 && st < 6.5 ? 0.0 : it / HW_SILL; vec2 p = vec2((q.x - 0.3 - 0.4 * r3) * m.x, (1.0 - q.y) * m.y); if (kind == 0.0) p.x = (fract(q.x * 2.0) - 0.5) * m.x * 0.5;
    float a = 0.0; vec3 k = vec3(0.0); float t2 = 0.05;
    if (kind < 0.5) {   // a pot with a plant
      float leaf = length((p - vec2(0.0, 0.30)) * vec2(1.0, 0.85)) - 0.13 - 0.055 * sin(atan(p.y - 0.24, p.x) * 9.0 + r * 50.0); a = 1.0 - smoothstep(-fw, fw, leaf); k = vec3(0.13, 0.24, 0.09) * (0.75 + 0.5 * fNoise(p * 38.0 + r * 30.0));
      if (p.y < 0.16 && abs(p.x) < 0.055 + 0.18 * p.y) { a = 1.0; k = r2 < 0.6 ? vec3(0.50, 0.25, 0.15) : vec3(0.60, 0.60, 0.57); }
    } else if (kind < 0.72) {   // a cat, sitting
      if (r2 < 0.5) p.x = -p.x; float b = length((p - vec2(0.0, 0.12)) / vec2(0.095, 0.15)) - 1.0, d = length((p - vec2(0.035, 0.30)) / vec2(0.06, 0.055)) - 1.0; vec2 e = vec2(abs(p.x - 0.035) - 0.036, p.y - 0.335); float ear = max(abs(e.x) * 1.9 + e.y - 0.05, -e.y - 0.02) * 12.0;
      float tail = length((p - vec2(-0.12, 0.03)) / vec2(0.10, 0.026)) - 1.0; a = 1.0 - smoothstep(-0.5, 0.5, min(min(b, d), min(ear, tail)) / max(fw * 12.0, 0.02)); k = r3 < 0.4 ? vec3(0.045, 0.042, 0.04) : r3 < 0.7 ? vec3(0.45, 0.26, 0.11) : vec3(0.34, 0.33, 0.31); k *= 0.85 + 0.3 * step(0.5, fract(p.y * 24.0 + p.x * 6.0));
    } else {   // a lamp
      float w = 0.13 - 0.35 * (p.y - 0.26); if (p.y > 0.26 && p.y < 0.46 && abs(p.x) < w) { a = 1.0; k = vec3(0.72, 0.62, 0.44); t2 = 1.5; } else if (p.y < 0.26 && abs(p.x) < 0.015 + 0.05 * smoothstep(0.2, 0.02, p.y) * step(p.y, 0.2)) { a = 1.0; k = vec3(0.25, 0.20, 0.14); }
    }
    c = mix(c, k, a); cov = max(cov, a); through = mix(through, t2, a);
  }
#endif
  return vec4(c, cov);
}
