// engine/materials.inl — the scanned surfaces (part of trace.inl, namespace eng): public/traced/lib/layers.txt lists them (tools/materials-bake.py), m<k>_c.jpg colour, m<k>_n.jpg normal x y + roughness, m<k>_a.jpg what keeps its own colour.
// Two texture arrays. Packed for this card in the background the first time (ASTC: colour 6x6, relief 4x4; a PC: BC1, BC7; neither: plain, smaller), kept in the user's folder; until they are there every layer is its own mean colour.
// ---- tunables ----
constexpr int MAT_COOKS = 4, MAT_PLAIN_PX = 256, MAT_VERSION = 2;
struct MatSet { int n = 0, px = 0; sg_pixel_format f[2]; std::vector<uint8_t> b[2]; std::vector<std::array<float, 3>> mean; bool list() {
    std::string t; if (!geo::datafs::read(geo::datafs::root() + "/public/traced/lib/layers.txt", t)) return false; std::istringstream s(t); int k; std::string name; float w; std::array<float, 3> m; while (s >> k >> name >> w >> m[0] >> m[1] >> m[2]) mean.push_back(m); n = (int)mean.size(); return n > 0; } };
static MatSet& matNew = *new MatSet; static std::atomic<int> matState{0};   // 0 nothing, 1 being packed, 2 packed, 3 on the card
bool matsReady() { return matState == 0 || matState == 3; }
static int matBlock(sg_pixel_format f) { return f == SG_PIXELFORMAT_ASTC_6x6_RGBA ? 6 : f == SG_PIXELFORMAT_RGBA8 ? 1 : 4; }
static size_t matBytes(sg_pixel_format f, int w) { const int d = matBlock(f), q = (w + d - 1) / d; return (size_t)q * q * (f == SG_PIXELFORMAT_RGBA8 ? 4 : f == SG_PIXELFORMAT_BC1_RGBA ? 8 : 16); }
/** one block of BC7 in mode 6: one line through the 16 colours, 16 steps on it */
static void bc7Block(const uint8_t* px, uint8_t* out) {
  static const int W[16] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64}; float mean[4] = {}, cov[4][4] = {}; for (int i = 0; i < 16; i++) for (int c = 0; c < 4; c++) mean[c] += px[i * 4 + c] / 16.f;
  for (int i = 0; i < 16; i++) for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) cov[a][b] += (px[i * 4 + a] - mean[a]) * (px[i * 4 + b] - mean[b]);
  float v[4] = {1, 1, 1, 0.5f}; for (int k = 0; k < 4; k++) { float q[4] = {}, l = 0; for (int a = 0; a < 4; a++) { for (int b = 0; b < 4; b++) q[a] += cov[a][b] * v[b]; l += q[a] * q[a]; } if (l < 1e-6f) break; l = 1 / std::sqrt(l); for (int a = 0; a < 4; a++) v[a] = q[a] * l; }
  float l2 = 0; for (float q : v) l2 += q * q; float lo = 1e9f, hi = -1e9f; for (int i = 0; i < 16; i++) { float d = 0; for (int c = 0; c < 4; c++) d += (px[i * 4 + c] - mean[c]) * v[c]; d /= l2; lo = std::min(lo, d); hi = std::max(hi, d); }
  int e[2][4], p[2]; for (int s = 0; s < 2; s++) { float best = 1e9f; for (int pb = 0; pb < 2; pb++) { float er = 0; int t[4]; for (int c = 0; c < 4; c++) { const float want = std::clamp(mean[c] + (s ? hi : lo) * v[c], 0.f, 255.f); t[c] = std::clamp((int)std::lround((want - pb) / 2), 0, 127); er += std::fabs(t[c] * 2 + pb - want); } if (er < best) { best = er; p[s] = pb; std::memcpy(e[s], t, sizeof t); } } }
  int E[2][4], ix[16]; for (int s = 0; s < 2; s++) for (int c = 0; c < 4; c++) E[s][c] = e[s][c] * 2 + p[s]; float d[4], dd = 0; for (int c = 0; c < 4; c++) { d[c] = (float)(E[1][c] - E[0][c]); dd += d[c] * d[c]; }
  for (int i = 0; i < 16; i++) { float t = 0; for (int c = 0; c < 4; c++) t += (px[i * 4 + c] - E[0][c]) * d[c]; ix[i] = dd > 0 ? std::clamp((int)std::lround(t / dd * 15), 0, 15) : 0; } (void)W;
  if (ix[0] > 7) { std::swap(p[0], p[1]); for (int c = 0; c < 4; c++) std::swap(e[0][c], e[1][c]); for (int& i : ix) i = 15 - i; }
  uint64_t w[2] = {}; int at = 0; auto put = [&](uint64_t x, int n) { for (int i = 0; i < n; i++, at++) w[at >> 6] |= ((x >> i) & 1) << (at & 63); }; put(64, 7); for (int c = 0; c < 4; c++) { put((uint64_t)e[0][c], 7); put((uint64_t)e[1][c], 7); } put((uint64_t)p[0], 1); put((uint64_t)p[1], 1); put((uint64_t)ix[0], 3); for (int i = 1; i < 16; i++) put((uint64_t)ix[i], 4); std::memcpy(out, w, 16);
}
static void matPack(sg_pixel_format f, const uint8_t* s, int w, uint8_t* o, astcenc_context* ctx) {
  if (f == SG_PIXELFORMAT_RGBA8) { std::memcpy(o, s, (size_t)w * w * 4); return; }
  if (ctx) { void* sl = (void*)s; astcenc_image im; im.dim_x = im.dim_y = (unsigned)w; im.dim_z = 1; im.data_type = ASTCENC_TYPE_U8; im.data = &sl; const astcenc_swizzle sw{ASTCENC_SWZ_R, ASTCENC_SWZ_G, ASTCENC_SWZ_B, ASTCENC_SWZ_A}; astcenc_compress_image(ctx, &im, &sw, o, matBytes(f, w), 0); astcenc_compress_reset(ctx); return; }
  for (int y = 0; y < w; y += 4) for (int x = 0; x < w; x += 4) { uint8_t b[64]; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) std::memcpy(b + (j * 4 + i) * 4, s + ((size_t)std::min(w - 1, y + j) * w + std::min(w - 1, x + i)) * 4, 4); if (f == SG_PIXELFORMAT_BC7_RGBA) { bc7Block(b, o); o += 16; } else { stb_compress_dxt_block(o, b, 0, STB_DXT_NORMAL); o += 8; } }
}
static std::string matFile(int k, const char* c) { const std::string d = geo::datafs::root() + "/public/traced/", n = "m" + std::to_string(k) + c + ".jpg"; geo::datafs::Info i; return geo::datafs::stat(d + "lib/" + n, i) ? d + "lib/" + n : d + n; }
static Ref<Image> matImage(const std::string& f, int px) { geo::datafs::Info i; if (!geo::datafs::stat(f, i)) return Ref<Image>(); Ref<Image> im = Image::load_from_file(String(f.c_str())); if (im.is_null() || im->is_empty()) return Ref<Image>(); im->convert(Image::FORMAT_RGBA8); if (im->get_width() != px) im->resize(px, px, Image::INTERPOLATE_LANCZOS); return im; }
static void matCook(MatSet& m) {
  const auto t0 = std::chrono::steady_clock::now(); uint64_t key = 1469598103934665603ull; auto mix = [&](const std::string& s) { for (unsigned char c : s) key = (key ^ c) * 1099511628211ull; };
  mix(std::to_string(MAT_VERSION) + " " + std::to_string(m.px) + " " + std::to_string((int)m.f[0]) + " " + std::to_string((int)m.f[1]) + " " + std::to_string(m.n)); for (int k = 0; k < m.n; k++) for (auto c : {"_c", "_n", "_a"}) { geo::datafs::Info i; const bool is = geo::datafs::stat(matFile(k, c), i); mix(is ? std::to_string(i.size) + "/" + std::to_string(i.mtime) : "-"); }
  std::vector<std::array<size_t, 2>> at; size_t all[2] = {}; for (int w = m.px; w; w >>= 1) { at.push_back({all[0], all[1]}); for (int c = 0; c < 2; c++) all[c] += matBytes(m.f[c], w) * m.n; }
  const char* tc = std::getenv("GP_TEXCACHE"); const std::string file = (tc && *tc ? std::string(tc) : userDir()) + "/surfaces-" + std::to_string(m.px) + ".pack"; for (int c = 0; c < 2; c++) m.b[c].resize(all[c]);
  { std::ifstream f(file, std::ios::binary); uint64_t k = 0; if (f && f.read((char*)&k, 8) && k == key && f.read((char*)m.b[0].data(), (std::streamsize)all[0]) && f.read((char*)m.b[1].data(), (std::streamsize)all[1])) return; }
  std::atomic<int> next{0}; auto work = [&] {
    astcenc_context* ctx[2] = {}; for (int c = 0; c < 2; c++) if (m.f[c] == SG_PIXELFORMAT_ASTC_6x6_RGBA || m.f[c] == SG_PIXELFORMAT_ASTC_4x4_RGBA) { astcenc_config cfg; const unsigned d = (unsigned)matBlock(m.f[c]); if (astcenc_config_init(ASTCENC_PRF_LDR, d, d, 1, ASTCENC_PRE_FASTEST, 0, &cfg) != ASTCENC_SUCCESS || astcenc_context_alloc(&cfg, 1, &ctx[c]) != ASTCENC_SUCCESS) return; }
    for (int k; (k = next++) < m.n;) for (int c = 0; c < 2; c++) {
      Ref<Image> im = matImage(matFile(k, c ? "_n" : "_c"), m.px); std::vector<uint8_t> a((size_t)m.px * m.px * 4, 128), h; if (im.is_valid()) { const PackedByteArray d = im->get_data(); std::memcpy(a.data(), d.ptr(), a.size()); } else std::fprintf(stderr, "engine: no material %d\n", k);
      if (c) { Ref<Image> q = matImage(matFile(k, "_a"), m.px); const PackedByteArray d = q.is_valid() ? q->get_data() : PackedByteArray(); for (size_t i = 3; i < a.size(); i += 4) a[i] = q.is_valid() ? d.ptr()[i - 3] : 0; } else for (size_t i = 3; i < a.size(); i += 4) a[i] = 255;
      for (int w = m.px, l = 0; w; w >>= 1, l++) { const size_t one = matBytes(m.f[c], w); matPack(m.f[c], a.data(), w, &m.b[c][at[(size_t)l][(size_t)c] + one * k], ctx[c]); if (w > 1) { const int q = w / 2; h.resize((size_t)q * q * 4); for (int y = 0; y < q; y++) for (int x = 0; x < q; x++) for (int e = 0; e < 4; e++) { const uint8_t* s = &a[((size_t)y * 2 * w + x * 2) * 4 + e]; h[((size_t)y * q + x) * 4 + e] = (uint8_t)((s[0] + s[4] + s[(size_t)w * 4] + s[(size_t)w * 4 + 4] + 2) / 4); } a.swap(h); } }
    }
    for (auto* q : ctx) if (q) astcenc_context_free(q);
  };
  std::vector<std::thread> t; for (int i = 1; i < MAT_COOKS; i++) t.emplace_back(work); work(); for (auto& x : t) x.join();
  const std::string tmp = file + ".tmp"; { std::ofstream f(tmp, std::ios::binary); f.write((const char*)&key, 8); for (auto& b : m.b) f.write((const char*)b.data(), (std::streamsize)b.size()); } std::rename(tmp.c_str(), file.c_str());
  std::fprintf(stderr, "engine: %d surfaces packed in %.1f s\n", m.n, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
}
static EngTex matTex(const MatSet& m, int c, sg_pixel_format f, int px, const std::vector<uint8_t>& b) { sg_image_desc d{}; d.type = SG_IMAGETYPE_ARRAY; d.width = d.height = px; d.num_slices = m.n; d.pixel_format = f; int l = 0; for (int w = px; w; w >>= 1) l++; d.num_mipmaps = l; d.data = {b.data(), b.size()}; return texOf(d, c ? "surfaces, relief" : "surfaces, colour"); }
static sg_view matView(const std::string& n) {
  static EngTex old[2]; EngTex* now[2] = {&tMatC, &tMatN};
  if (!tMatC.img.id) {   // (layer 8's third channel is the lawn's clumps, not roughness: the middle, or all grass is straw)
    MatSet& m = matNew; if (!m.list()) { std::fprintf(stderr, "engine: no list of surfaces\n"); m.n = 1; m.mean = {{0.4f, 0.4f, 0.4f}}; }
    for (int c = 0; c < 2; c++) { std::vector<uint8_t> b; for (int w = 4; w; w >>= 1) for (int k = 0; k < m.n; k++) for (int i = 0; i < w * w; i++) for (int e = 0; e < 4; e++) { float v = 0.5f; if (!c && e < 3) { float lo = 0, hi = 1; for (int s = 0; s < 12; s++) { v = (lo + hi) / 2; (v * v * (0.3f + 0.7f * v) < m.mean[(size_t)k][(size_t)e] ? lo : hi) = v; } } b.push_back(c ? (e < 2 ? 128 : e == 2 ? (k == 8 ? 128 : 210) : 0) : e == 3 ? 255 : (uint8_t)std::lround(v * 255)); } *now[c] = matTex(m, c, SG_PIXELFORMAT_RGBA8, 4, b); }
    if (topts.scans && m.n > 1) {
      const bool astc = sg_query_pixelformat(SG_PIXELFORMAT_ASTC_6x6_RGBA).sample && gAstc, bc = sg_query_pixelformat(SG_PIXELFORMAT_BC7_RGBA).sample && gBc; m.f[0] = astc ? SG_PIXELFORMAT_ASTC_6x6_RGBA : bc ? SG_PIXELFORMAT_BC1_RGBA : SG_PIXELFORMAT_RGBA8; m.f[1] = astc ? SG_PIXELFORMAT_ASTC_4x4_RGBA : bc ? SG_PIXELFORMAT_BC7_RGBA : SG_PIXELFORMAT_RGBA8;
      m.px = astc || bc ? topts.scanPx : std::min(topts.scanPx, MAT_PLAIN_PX); matState = 1; std::thread([] { matCook(matNew); matState = 2; }).detach();
    }
  }
  if (matState == 2) {   // one array a frame, so that neither is felt
    static int c = 0; static int64_t last = -1; if (last != frameNo) { last = frameNo; old[c] = *now[c]; *now[c] = matTex(matNew, c, matNew.f[c], matNew.px, matNew.b[c]); stats.texBytes += (int64_t)matNew.b[c].size(); std::vector<uint8_t>().swap(matNew.b[c]); if (++c == 2) matState = 3; }
  }
  static int64_t gone = 0; if (matState == 3 && old[0].img.id) { if (!gone) gone = frameNo + 8; else if (frameNo > gone) for (auto& t : old) { sg_destroy_view(t.view); sg_destroy_image(t.img); t = {}; } }
  return n == "tr_matN" ? tMatN.view : tMatC.view;
}
