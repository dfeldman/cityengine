// trace_grid_png.hpp — debug: the windows of trace_grid.hpp from above as a PNG (tests/trace_grid_test.cpp PNG=, the game's GP_TRACEGRID_PNG=)
#pragma once
#include <cstdio>
#include "trace_grid.hpp"
namespace geo::trace {
inline void png(const std::string& f, int w, int h, const std::vector<uint8_t>& rgb) {
  std::vector<uint8_t> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), &rgb[(size_t)(y * w * 3)], &rgb[(size_t)(y * w * 3)] + w * 3); }
  uLongf n = compressBound(raw.size()); std::vector<uint8_t> z(n); compress(z.data(), &n, raw.data(), raw.size()); z.resize(n);
  FILE* o = std::fopen(f.c_str(), "wb"); if (!o) return; std::fwrite("\x89PNG\r\n\x1a\n", 1, 8, o);
  const auto chunk = [&](const char* t, const std::vector<uint8_t>& d) { std::vector<uint8_t> b(t, t + 4); b.insert(b.end(), d.begin(), d.end()); const auto be = [&](uint32_t v) { const uint8_t q[4] = {(uint8_t)(v >> 24), (uint8_t)(v >> 16), (uint8_t)(v >> 8), (uint8_t)v}; std::fwrite(q, 1, 4, o); }; be((uint32_t)d.size()); std::fwrite(b.data(), 1, b.size(), o); be((uint32_t)crc32(0, b.data(), (uInt)b.size())); };
  chunk("IHDR", {0, 0, (uint8_t)(w >> 8), (uint8_t)w, 0, 0, (uint8_t)(h >> 8), (uint8_t)h, 8, 2, 0, 0, 0}); chunk("IDAT", z); chunk("IEND", {}); std::fclose(o);
}
/** the window from above, north up, lit by a ray walked through the cells to the sun (what the renderer does): left the fine one, right the coarse one */
inline void picture(const TraceGrid& g, const std::string& f, double x, double z) {
  const int S = 400; std::vector<uint8_t> im((size_t)S * S * 2 * 3);
  for (int w = 0; w < 2; w++) for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) {
    const double c = w ? COARSE : FINE, m = N * c / S * 0.98, px = x + (i - S / 2) * m, pz = z - (j - S / 2) * m; const GridWindow& W = w ? g.coarse : g.fine; const int ci = (int)std::floor(px / c), cj = (int)std::floor(pz / c); uint8_t* o = &im[(size_t)(j * S * 2 + i + w * S) * 3];
    if (!W.valid.has(ci, cj)) { o[0] = 255; o[1] = 0; o[2] = 255; continue; }
    const auto K = [&](int a, int b) { return (size_t)(b & (N - 1)) * N + (size_t)(a & (N - 1)); }; const size_t k = K(ci, cj); const uint16_t* h = &W.H[k * 4];
    const double crown = W.V[k * 4 + 1] ? decY(h[0]) + W.V[k * 4 + 1] / 4.0 : -1e9; double y = std::max({decY(h[0]), h[1] ? decY(h[1]) : -1e9, h[2] ? decY(h[2]) : -1e9}); const bool isC = crown > y, isS = !isC && h[1] && decY(h[1]) >= y; y = std::max(y, crown);
    const uint16_t q = isC || isS ? W.C[k * 2 + 1] : W.C[k * 2]; double light = 1; y += 0.1;
    for (double t = c; t < 150 * c / FINE && light > 0.05; t += c) { const int a = (int)std::floor((px - t * 0.7) / c), b = (int)std::floor((pz + t * 0.7) / c); if (!W.valid.has(a, b)) break; const size_t n = K(a, b); const uint16_t* e = &W.H[n * 4]; const double yy = y + t * 1.0; if (e[1] && decY(e[1]) > yy) light *= 1 - (W.V[n * 4 + 3] >> 4) / 15.0; if (e[2] && decY(e[2]) > yy && decY(e[3]) < yy) light *= 1 - (W.V[n * 4 + 3] & 15) / 15.0; if (W.V[n * 4 + 1] && decY(e[0]) + W.V[n * 4 + 1] / 4.0 > yy && decY(e[0]) + W.V[n * 4] / 4.0 < yy) light *= 0.8; }
    light = 0.4 + 0.75 * light; const double r = (q >> 11) / 31.0, gg = ((q >> 5) & 63) / 63.0, b = (q & 31) / 31.0; o[0] = (uint8_t)std::min(255.0, r * light * 255); o[1] = (uint8_t)std::min(255.0, gg * light * 255); o[2] = (uint8_t)std::min(255.0, b * light * 255);
  }
  png(f, S * 2, S, im);
}
}  // namespace geo::trace
