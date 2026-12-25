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
#if FACADE_DETAIL > 1
float hw_oval(vec2 p, vec2 c, vec2 r) { return (length((p - c) / r) - 1.0) * min(r.x, r.y); }
// a cat on the sill (p: metres, y up from it): five ways to sit or lie, eight coats, each its own size
vec4 hw_cat(vec2 p, float r, float fw) {
  float how = fract(r * 91.3), coat = floor(fract(r * 157.9) * 8.0), own = fract(r * 271.1); if (fract(r * 33.1) < 0.5) p.x = -p.x; p /= 0.86 + 0.26 * fract(r * 61.7);
  vec2 hd; float d; bool asleep = false;
  if (how < 0.30) { hd = vec2(0.03, 0.30); d = min(hw_oval(p, vec2(0.0, 0.12), vec2(0.095, 0.15)), hw_oval(p, vec2(-0.12, 0.03), vec2(0.10, 0.026))); }   // sitting
  else if (how < 0.52) { hd = vec2(0.10, 0.175); d = min(hw_oval(p, vec2(-0.02, 0.085), vec2(0.17, 0.095)), hw_oval(p, vec2(-0.17, 0.03), vec2(0.07, 0.028))); }   // a loaf, paws tucked in
  else if (how < 0.72) { hd = vec2(0.11, 0.070); d = min(hw_oval(p, vec2(0.0, 0.070), vec2(0.18, 0.085)), hw_oval(p, vec2(0.02, 0.022), vec2(0.18, 0.024))); asleep = true; }   // curled up
  else if (how < 0.87) { hd = vec2(0.18, 0.285); d = min(hw_oval(p, vec2(0.0, 0.205), vec2(0.18, 0.066)), hw_oval(p, vec2(-0.175, 0.33), vec2(0.020, 0.14))); vec2 l = abs(vec2(abs(abs(p.x) - 0.105) - 0.024, p.y - 0.10)) - vec2(0.013, 0.10); d = min(d, max(l.x, l.y)); }   // standing side on, tail up
  else { hd = vec2(0.0, 0.43); d = min(hw_oval(p, vec2(0.0, 0.20), vec2(0.078, 0.21)), min(hw_oval(vec2(abs(p.x), p.y), vec2(0.066, 0.40), vec2(0.018, 0.075)), hw_oval(p, vec2(0.11, 0.03), vec2(0.09, 0.022)))); }   // up on its hind legs, paws on the glass
  vec2 f = p - hd, e = vec2(abs(f.x) - 0.036, f.y - 0.038); float head = min(hw_oval(f, vec2(0.0), vec2(0.060, 0.053)), max(abs(e.x) * 1.9 + e.y - 0.036, -e.y - 0.02) * 0.5); d = min(d, head);
  float a = 1.0 - smoothstep(-fw, fw, d), bars = smoothstep(0.35, 0.65, 0.5 + 0.5 * sin((p.x * 0.8 + p.y * 0.35) * 150.0 + 3.0 * sin(p.y * 30.0 + own * 9.0))), n1 = fNoise(p * 17.0 + r * 40.0), n2 = fNoise(p * 14.0 + r * 70.0 + 9.0), fine = 1.0 - smoothstep(0.004, 0.012, fw);
  float bib = step(hw_oval(p, vec2(hd.x * 0.6, hd.y * 0.62), vec2(0.045, max(hd.y * 0.30, 0.03))), 0.0), feet = step(p.y, 0.022), chin = step(hw_oval(f, vec2(0.0, -0.030), vec2(0.026, 0.022)), 0.0); vec3 k, eye = own < 0.5 ? vec3(0.55, 0.60, 0.12) : vec3(0.70, 0.42, 0.08);
  const vec3 WHITE = vec3(0.70, 0.68, 0.64), BLACK = vec3(0.045, 0.042, 0.040), GINGER = vec3(0.52, 0.27, 0.10);
  if (coat < 0.5) k = BLACK;
  else if (coat < 1.5) k = mix(BLACK, WHITE, max(bib, max(feet, chin)));                                     // a dinner jacket
  else if (coat < 2.5) k = mix(mix(GINGER, GINGER * 0.62, bars * fine), WHITE, own > 0.5 ? max(bib, chin) : 0.0);
  else if (coat < 3.5) k = mix(vec3(0.34, 0.32, 0.28), vec3(0.13, 0.12, 0.11), bars * fine);
  else if (coat < 4.5) k = WHITE;
  else if (coat < 5.5) k = n1 > 0.56 ? GINGER : n2 > 0.56 ? BLACK : WHITE;                                    // three colours in patches
  else if (coat < 6.5) { float mask = max(max(1.0 - smoothstep(0.020, 0.045, length(f + vec2(0.0, 0.008))), step(0.034, f.y) * step(head, 0.0)), max(feet, smoothstep(-0.10, -0.16, p.x))); k = mix(vec3(0.62, 0.54, 0.42), vec3(0.12, 0.085, 0.065), mask); eye = vec3(0.16, 0.36, 0.62); }   // a Siamese
  else k = mix(BLACK, GINGER * 0.75, smoothstep(0.45, 0.55, n1 * 0.6 + n2 * 0.4));                            // tortoiseshell
  if (fw < 0.008) { vec2 q = vec2(abs(f.x) - 0.023, f.y - 0.004); if (asleep) k *= 1.0 - 0.6 * step(abs(q.x), 0.010) * step(abs(q.y + 0.004), 0.0022); else { k = mix(k, eye, step(length(q / vec2(1.0, 0.8)), 0.0095)); k = mix(k, vec3(0.01), step(length(q / vec2(0.35, 0.9)), 0.0075)); } k = mix(k, vec3(0.42, 0.20, 0.18), step(length((f + vec2(0.0, 0.014)) / vec2(1.0, 0.7)), 0.0055)); }   // eyes, nose
  return vec4(k * (0.88 + 0.24 * n2), a);
}
#endif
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
    } else if (kind < 0.72) {   // a cat
      vec4 cat = hw_cat(p, r, fw); a = cat.a; k = cat.rgb;
    } else {   // a lamp
      float w = 0.13 - 0.35 * (p.y - 0.26); if (p.y > 0.26 && p.y < 0.46 && abs(p.x) < w) { a = 1.0; k = vec3(0.72, 0.62, 0.44); t2 = 1.5; } else if (p.y < 0.26 && abs(p.x) < 0.015 + 0.05 * smoothstep(0.2, 0.02, p.y) * step(p.y, 0.2)) { a = 1.0; k = vec3(0.25, 0.20, 0.14); }
    }
    c = mix(c, k, a); cov = max(cov, a); through = mix(through, t2, a);
  }
#endif
  return vec4(c, cov);
}
