#!/usr/bin/env python3
"""The letterings of the drawn shopfronts (geo/shop_signs.hpp): free fonts (SIL OFL / Apache, Google Fonts) into one page of distances.
  python3 -I tools/sign-fonts.py          reads build/poi-src/fonts/<name>/<name>.ttf, writes assets/signs/glyphs-shop.png + .json (needs PIL and a C++ compiler)
The page's grey is the distance to the letter's edge: 128 on it, RANGE texels from black to white. Every font is set so that its capitals are CAP of the size high,
and the boxes are measured from the middle of a capital, so a name sits in the middle of its board whatever the font. Order = the numbers in shop_signs.hpp FACE."""
import json, os, struct, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFont
PORT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); SRC = os.path.join(PORT, 'build/poi-src/fonts'); OUT = os.path.join(PORT, 'assets/signs')
BASE, UP, RANGE, W, CAP = 56, 4, 10, 2048, 0.72
FONTS = [('lobster', 0), ('pacifico', 0), ('yellowtail', 0), ('kaushanscript', 0), ('greatvibes', 0), ('playfairdisplay', 700), ('abrilfatface', 0), ('cinzel', 700), ('limelight', 0), ('alfaslabone', 0), ('bebasneue', 0),
         ('oswald', 600), ('josefinsans', 600), ('poppins', 0), ('caveatbrush', 0), ('permanentmarker', 0), ('amaticsc', 0), ('poiretone', 0), ('righteous', 0), ('tiltneon', 0), ('rye', 0), ('cormorantgaramond', 700)]
FAT = {'poiretone': 3, 'greatvibes': 2, 'amaticsc': 2, 'tiltneon': 1}   # (hairlines, this much thicker, of UP * BASE)
CHARS = [chr(c) for c in range(33, 127) if chr(c) not in '<>[]\\^_`{|}~'] + list('ÀÂÄÇÈÉÊËÎÏÔÖÙÛÜŸŒÆÑÁÍÓÚàâäçèéêëîïôöùûüÿœæñáíóúß’‘“”–—…•·°½€')
CPP = r'''
#include <cstdio>
#include <cmath>
#include <vector>
#include <cstdint>
#include <algorithm>
static void line(std::vector<float>& f, int n, std::vector<int>& v, std::vector<float>& z, std::vector<float>& d) { int k = 0; v[0] = 0; z[0] = -1e20f; z[1] = 1e20f;
  for (int q = 1; q < n; q++) { float s; do { const int p = v[k]; s = ((f[q] + (float)q * q) - (f[p] + (float)p * p)) / (2.f * q - 2.f * p); } while (s <= z[k] && --k >= 0); k++; v[k] = q; z[k] = s; z[k + 1] = 1e20f; }
  k = 0; for (int q = 0; q < n; q++) { while (z[k + 1] < q) k++; d[q] = (float)(q - v[k]) * (q - v[k]) + f[v[k]]; } }
static void edt(std::vector<float>& g, int w, int h) { const int n = std::max(w, h) + 2; std::vector<float> f(n), z(n + 1), d(n); std::vector<int> v(n);
  for (int x = 0; x < w; x++) { for (int y = 0; y < h; y++) f[y] = g[y * w + x]; line(f, h, v, z, d); for (int y = 0; y < h; y++) g[y * w + x] = d[y]; }
  for (int y = 0; y < h; y++) { for (int x = 0; x < w; x++) f[x] = g[y * w + x]; line(f, w, v, z, d); for (int x = 0; x < w; x++) g[y * w + x] = d[x]; } }
int main(int, char** a) { FILE* i = fopen(a[1], "rb"); FILE* o = fopen(a[2], "wb"); const int up = atoi(a[3]); const float range = atof(a[4]) * up; int s[2];
  while (fread(s, 4, 2, i) == 2) { const int w = s[0], h = s[1]; std::vector<uint8_t> p(w * h); if (fread(p.data(), 1, p.size(), i) != p.size()) return 1; std::vector<float> in(w * h), ou(w * h);
    for (int k = 0; k < w * h; k++) { in[k] = p[k] > 127 ? 0 : 1e12f; ou[k] = p[k] > 127 ? 1e12f : 0; } edt(in, w, h); edt(ou, w, h);
    for (int y = 0; y < h / up; y++) for (int x = 0; x < w / up; x++) { float t = 0; for (int j = 0; j < up; j++) for (int l = 0; l < up; l++) { const int k = (y * up + j) * w + x * up + l; t += std::sqrt(ou[k]) - std::sqrt(in[k]) + (ou[k] > 0 ? -.5f : .5f); }
      fputc((int)std::min(255.f, std::max(0.f, 127.5f + 255 * t / (up * up) / range)), o); } }
  fclose(o); return 0; }
'''
def main():
    items, styles = [], []
    for si, (name, w) in enumerate(FONTS):
        path = os.path.join(SRC, name, name + '.ttf')
        def font(px):
            f = ImageFont.truetype(path, px)
            if w: f.set_variation_by_axes([w])
            return f
        f = font(400); b = f.getbbox('H', anchor='ls'); size = round(400 * CAP * BASE * UP / (b[3] - b[1])); f = font(size); b = f.getbbox('H', anchor='ls'); mid = (b[1] + b[3]) / 2 / UP; fat = FAT.get(name, 0)
        from_notdef = (f.getmask('\uffff').size, bytes(f.getmask('\uffff'))); G = {'32': {'a': round(f.getlength(' ') / UP, 2)}}
        for ch in CHARS:
            m = f.getmask(ch)
            if (m.size, bytes(m)) == from_notdef and m.size[0] > 0: continue
            x0, y0, x1, y1 = f.getbbox(ch, anchor='ls', stroke_width=fat); g = {'a': round(f.getlength(ch) / UP, 2)}; G[str(ord(ch))] = g
            if x1 <= x0: continue
            pad = RANGE // 2 + 1; ox, oy = x0 // UP - pad, y0 // UP - pad; gw, gh = -(-x1 // UP) + pad - ox, -(-y1 // UP) + pad - oy
            im = Image.new('L', (gw * UP, gh * UP)); ImageDraw.Draw(im).text((-ox * UP, -oy * UP), ch, font=f, fill=255, anchor='ls', stroke_width=fat); g.update(w=gw, h=gh, ox=ox, oy=round(oy - mid, 2)); items.append((g, im))
        styles.append({'font': name, 'glyphs': G})
    with tempfile.TemporaryDirectory() as t:
        open(t + '/d.cpp', 'w').write('#include <cstdlib>\n' + CPP); subprocess.check_call(['c++', '-O2', '-std=c++17', t + '/d.cpp', '-o', t + '/d'])
        with open(t + '/in', 'wb') as o:
            for g, im in items: o.write(struct.pack('<2i', *im.size)); o.write(im.tobytes())
        subprocess.check_call([t + '/d', t + '/in', t + '/out', str(UP), str(RANGE)]); d = open(t + '/out', 'rb').read()
    at = 0; pics = []
    for g, im in items: n = g['w'] * g['h']; pics.append((g, Image.frombytes('L', (g['w'], g['h']), d[at:at + n]))); at += n
    pics.sort(key=lambda q: -q[0]['h']); x, y, row = 80, 0, 40
    for g, p in pics:
        if x + g['w'] > W: x, y, row = 0, y + row, 0
        g['x'], g['y'] = x, y; x += g['w']; row = max(row, g['h'])
    H = (y + row + 255) // 256 * 256; page = Image.new('L', (W, H)); page.paste(255, (40, 0, 72, 32))
    for g, p in pics: page.paste(p, (g['x'], g['y']))
    page.save(os.path.join(OUT, 'glyphs-shop.png'), optimize=True)
    json.dump({'base': BASE, 'w': W, 'h': H, 'range': RANGE, 'blank': [16, 16], 'solid': [56, 16], 'styles': styles}, open(os.path.join(OUT, 'glyphs-shop.json'), 'w'), separators=(',', ':')); print(W, H, len(items), 'letters')
main()
