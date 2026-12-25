// engine/trace.inl — the traced light's passes and textures (part of render.cpp, namespace eng). Shader side: port/shaders/traced.gdshaderinc, whose b_tr[] is Tr below.
// Each frame: the grid's changes go up -> the sky's picture (a strip of the next one each frame, SKY_STRIPS in all; SKY_HURRY at once when the light has changed; at the start the whole of it) -> the sun's shadow pictures -> a share of the bounced light -> the scene reads them all.
// ---- tunables ----
static int SHADOW_PX = 2048; constexpr int CASCADES = 3, SKY_MIPS = 6, SKY_STRIPS = 32, SKY_HURRY = 8, TR_VEC4 = 89, TR_LAMP0 = 24;
constexpr int PROBE_W = 792, PROBE_H = 528, PROBE_EVERY = 6, PROBE_RAYS = 6, PROBE_KEEP = 40; constexpr double PROBE_CELL[2] = {3, 16};
constexpr float CAS_R[CASCADES] = {13, 52, 210}, CAS_AHEAD = 0.55f, CAS_DEPTH = 700; constexpr int CAS_EVERY[CASCADES] = {1, 2, 5};
constexpr float CAS_SMALL[CASCADES] = {0, 0.12f, 0.5f};      // boxes smaller than this (m) throw no shadow there
constexpr size_t STAGE_MIN = 4 << 20;
TUNE(float, EYE_KEY, 0.17f); TUNE(float, EYE_LEAST, 0.62f); TUNE(float, EYE_MOST, 2.2f); TUNE(float, EYE_MOST_NIGHT, 1.f); TUNE(float, EYE_RATE, 0.03f); TUNE(float, EYE_BRIGHT, 0.55f); TUNE(float, EYE_BRIGHT_LEAST, 0.22f); TUNE(float, EYE_BRIGHT_WET, 1.f);   // (EYE_BRIGHT: after dark and in rain the bright parts together, their mean square, may not come out brighter than this: the eye closes further, down to EYE_BRIGHT_LEAST)   // the eye: how far it moves the hour's exposure, and how fast
TUNE(float, NOBOUNCE_R, 1.06f); TUNE(float, NOBOUNCE_G, 0.93f); TUNE(float, NOBOUNCE_B, 0.68f); TUNE(float, NIGHT_FILL, 0.022f); TUNE(float, NIGHT_FILL_UP, 0.55f); TUNE(float, NIGHT_FILL_FALL, 26.f); TUNE(float, NIGHT_FILL_MOST, 0.24f);   // the browser without bounced light: what the lamps round the rider and lit shops give walls and road by way of each other, a share of each lamp's light; how far a lamp counts, m; the most
TUNE(float, STREET_SKY, 0.6f); TUNE(float, STREET_GROUND, 1.f);   // without bounced light: the share of the open sky (and of the ground's light) that a street gets, on average
static Light light_; Light& light() { return light_; } static TraceOpts topts; TraceOpts& traceOpts() { return topts; }
static std::vector<Lamp> lampsNow; void lamps(std::vector<Lamp> v) { lampsNow = std::move(v); }
static_assert(sizeof Tr == TR_VEC4 * 16, "bake_shaders.py TRACE_N");
struct EngTex { sg_image img{}; sg_view view{}; };
static int SKY_W = 2048, SKY_H = 1024, skyMore = 2, skyFront = 0; static double skyBegun[2] = {};   // skyMore: levels beyond a 512 picture's
static EngTex tH, tV, tC, tM, tSky[2], tShadow, tMatC, tMatN; static sg_view skyAtt[2][SKY_MIPS + 3], skyLvl[2][SKY_MIPS + 3], casAtt[CASCADES]; static RT probe[2], eyeRT[2]; static int probeAt = 0, eyeAt = 0; static float probeOld[4] = {}; 
struct UpRect { int layer; geo::trace::Rect r; }; static std::vector<UpRect> ups; static bool mipUp[2] = {}, gridUp = false; static geo::trace::TraceGrid* tgrid = nullptr;
static sg_buffer stage{}; static size_t stageCap = 0; static bool traceMade = false; static double casC[CASCADES][3]; static bool casDrawn[CASCADES] = {}; static float lightRot[9];

void traceGrid(geo::trace::TraceGrid* g) {
  if (headless) return; if (g != tgrid) { tgrid = g; ups.clear(); gridUp = false; if (g) for (int l = 0; l < 2; l++) { ups.push_back({l, {0, 0, geo::trace::N, geo::trace::N}}); mipUp[l] = true; } return; } if (!g) return;
  for (int l = 0; l < 2; l++) { const auto& w = l ? g->coarse : g->fine; for (auto& r : w.dirty) ups.push_back({l, r}); mipUp[l] |= w.mipDirty; }
}
static EngTex texOf(sg_image_desc d, const char* label) { d.label = label; EngTex t; t.img = sg_make_image(&d); sg_view_desc v{}; v.texture.image = t.img; t.view = sg_make_view(&v); return t; }
static void traceMake() {
  if (traceMade) return; traceMade = true;
  auto grid = [](sg_pixel_format f, int n, int mips, const char* s) { sg_image_desc d{}; d.type = SG_IMAGETYPE_ARRAY; d.width = d.height = n; d.num_slices = 2; d.num_mipmaps = mips; d.pixel_format = f; d.usage.copy_dst = true; return texOf(d, s); };
  tH = grid(SG_PIXELFORMAT_RGBA16UI, 1024, 1, "grid heights"); tV = grid(SG_PIXELFORMAT_RGBA8UI, 1024, 1, "grid crowns"); tC = grid(SG_PIXELFORMAT_RG16UI, 1024, 1, "grid colours"); tM = grid(SG_PIXELFORMAT_R16UI, 512, 10, "grid mips");
  SKY_W = std::clamp(topts.skyPx, 512, 4096); SKY_H = SKY_W / 2; skyMore = 0; while (512 << skyMore < SKY_W) skyMore++; SKY_W = 512 << skyMore; SKY_H = SKY_W / 2;
  for (int t = 0; t < 2; t++) { sg_image_desc d{}; d.width = SKY_W; d.height = SKY_H; d.num_mipmaps = SKY_MIPS + skyMore; d.pixel_format = HDR; d.usage.color_attachment = true; tSky[t] = texOf(d, "sky"); for (int i = 0; i < SKY_MIPS + skyMore; i++) { sg_view_desc v{}; v.color_attachment.image = tSky[t].img; v.color_attachment.mip_level = i; skyAtt[t][i] = sg_make_view(&v); v = {}; v.texture.image = tSky[t].img; v.texture.mip_levels = {i, 1}; skyLvl[t][i] = sg_make_view(&v); } }
  SHADOW_PX = topts.shadowPx; { sg_image_desc d{}; d.type = SG_IMAGETYPE_ARRAY; d.width = d.height = SHADOW_PX; d.num_slices = CASCADES; d.pixel_format = SG_PIXELFORMAT_DEPTH; d.usage.depth_stencil_attachment = true; tShadow = texOf(d, "sun shadows"); for (int i = 0; i < CASCADES; i++) { sg_view_desc v{}; v.depth_stencil_attachment.image = tShadow.img; v.depth_stencil_attachment.slice = i; casAtt[i] = sg_make_view(&v); } }
  { sg_sampler_desc d{}; d.min_filter = d.mag_filter = SG_FILTER_LINEAR; d.compare = SG_COMPAREFUNC_GREATER_EQUAL; d.wrap_u = d.wrap_v = SG_WRAP_CLAMP_TO_EDGE; cmpSmp = sg_make_sampler(&d); }
}
#include "materials.inl"
static bool shadowPass = false; static EngTex tNoShadow;   // GL: a picture being drawn may not be read, and some shadow throwers (cut-out leaves, railings) carry the sun's shadow among their textures
static sg_view engView(const std::string& n) { if (n == "roomPics") return ((roomPics.is_valid() && roomPics->gpu ? roomPics : whiteArr)->gpu)->view;   // (the browser's shop panes: tools/lite_shaders.py ROOM_TEX)
 
  if (shadowPass && n == "tr_shadow") { if (!tNoShadow.img.id) { sg_image_desc d{}; d.type = SG_IMAGETYPE_ARRAY; d.width = d.height = 4; d.num_slices = CASCADES; d.pixel_format = SG_PIXELFORMAT_DEPTH; d.usage.depth_stencil_attachment = true; tNoShadow = texOf(d, "no shadow"); } return tNoShadow.view; }
  if (n == "tr_H") return tH.view; if (n == "tr_V") return tV.view; if (n == "tr_C") return tC.view; if (n == "tr_M") return tM.view; if (n == "tr_sky") return tSky[skyFront].view; if (n == "tr_shadow") return tShadow.view; if (n == "tr_probe") return probe[probeAt].tex; return matView(n);
}
/** the grid's changes: through one staging buffer, whole blocks */
static void gridUpload() {
  if (!tgrid || (ups.empty() && !mipUp[0] && !mipUp[1])) return; using namespace geo::trace; static std::vector<uint8_t> b; b.clear(); struct Copy { sg_image img; int mip, x, y, layer, w, h, row; size_t at; }; std::vector<Copy> cs;
  auto put = [&](sg_image img, int mip, int layer, const uint8_t* src, int W, int px, Rect r) { const int w = r.x1 - r.x0, h = r.z1 - r.z0, row = (w * px + 255) & ~255; if (w <= 0 || h <= 0) return; const size_t at = b.size(); b.resize(at + (size_t)row * h); for (int j = 0; j < h; j++) std::memcpy(&b[at + (size_t)j * row], src + ((size_t)(r.z0 + j) * W + r.x0) * px, (size_t)w * px); cs.push_back({img, mip, r.x0, r.z0, layer, w, h, row, at}); };
  for (auto& u : ups) {
    const GridWindow& g = u.layer ? tgrid->coarse : tgrid->fine; put(tH.img, 0, u.layer, (const uint8_t*)g.H.data(), N, 8, u.r); put(tV.img, 0, u.layer, g.V.data(), N, 4, u.r); put(tC.img, 0, u.layer, (const uint8_t*)g.C.data(), N, 4, u.r);
    for (int l = 0; l < 5; l++) put(tM.img, l, u.layer, (const uint8_t*)g.mip[(size_t)l].data(), 512 >> l, 2, {u.r.x0 >> (l + 1), u.r.z0 >> (l + 1), std::max(u.r.x1 >> (l + 1), (u.r.x0 >> (l + 1)) + 1), std::max(u.r.z1 >> (l + 1), (u.r.z0 >> (l + 1)) + 1)});
  }
  for (int w = 0; w < 2; w++) if (mipUp[w]) { const GridWindow& g = w ? tgrid->coarse : tgrid->fine; for (int l = 5; l < 10; l++) put(tM.img, l, w, (const uint8_t*)g.mip[(size_t)l].data(), 512 >> l, 2, {0, 0, 512 >> l, 512 >> l}); mipUp[w] = false; }
  ups.clear(); if (b.empty()) return;
  if (b.size() > stageCap || (stageCap > 4 * STAGE_MIN && b.size() * 4 < stageCap)) { if (stage.id) sg_destroy_buffer(stage); stageCap = std::max(STAGE_MIN, b.size() * 5 / 4) & ~(size_t)255; sg_buffer_desc d{}; d.size = stageCap; d.usage.staging_buffer = true; d.usage.write_transient = true; d.usage.copy_src = true; stage = sg_make_buffer(&d); }
  sg_write_buffer_desc wd{}; wd.src.data = {b.data(), b.size()}; wd.dst.buffer = stage; wd.size = b.size(); sg_write_buffer_transient(&wd);
  for (auto& c : cs) { sg_copy_buffer_to_image_desc d{}; d.src.buffer = stage; d.src.offset = c.at; d.src.bytes_per_row = c.row; d.src.bytes_per_slice = c.row * c.h; d.dst.image = c.img; d.dst.mip_level = c.mip; d.dst.x = c.x; d.dst.y = c.y; d.dst.slice = c.layer; d.size.width = c.w; d.size.height = c.h; d.size.num_slices = 1; sg_copy_buffer_to_image(&d); }
  if (b.capacity() > 2 * STAGE_MIN) std::vector<uint8_t>().swap(b);   // (the first upload is both whole windows, some 60 MB; the later ones are strips)
  gridUp = true;
}
static float mean3(const float* a) { return (a[0] + a[1] + a[2]) / 3; }
/** where each shadow picture stands this frame (before the walk: what it holds is asked there). Light space: x right, y up, z toward the sun; engine frame */
static bool casNow[CASCADES] = {}; static float casBox[CASCADES][3];
static void shadowPlaces(const Basis& cam) {
  const float n = std::sqrt(light_.toSun[0] * light_.toSun[0] + light_.toSun[1] * light_.toSun[1] + light_.toSun[2] * light_.toSun[2]); const Vector3 z(light_.toSun[0] / n, light_.toSun[1] / n, -light_.toSun[2] / n), x = Vector3(0, 1, 0).cross(z).normalized(), y = z.cross(x);
  const float R[9] = {x.x, x.y, x.z, y.x, y.y, y.z, z.x, z.y, z.z}; const bool turned = std::memcmp(R, lightRot, sizeof R) != 0; std::memcpy(lightRot, R, sizeof R); Vector3 fw = -cam.get_column(2); fw.y = 0; fw = fw.normalized();
  const float sun = light_.sun[0] + light_.sun[1] + light_.sun[2];
  for (int k = 0; k < CASCADES; k++) {
    casNow[k] = topts.shadows > k && sun > 0.003f && (turned || !casDrawn[k] || frameNo % CAS_EVERY[k] == k % CAS_EVERY[k]); if (casNow[k]) { const Vector3 c = eye + fw * (CAS_R[k] * CAS_AHEAD); const double px = 2.0 * CAS_R[k] / SHADOW_PX; for (int a = 0; a < 3; a++) { const double v = (double)R[a * 3] * c.x + (double)R[a * 3 + 1] * c.y + (double)R[a * 3 + 2] * c.z; casC[k][a] = a < 2 ? std::floor(v / px) * px : v; } casDrawn[k] = true; }
    if (topts.shadows <= k || sun <= 0.003f) casDrawn[k] = false; for (int a = 0; a < 3; a++) casBox[k][a] = (float)(casC[k][a] - ((double)R[a * 3] * eye.x + (double)R[a * 3 + 1] * eye.y + (double)R[a * 3 + 2] * eye.z));
  }
}
static int shadowMask(const AABB& b) {
  int m = 0; const Vector3 c = b.get_center() - eye, e = b.size * 0.5f; const float big = std::max({b.size.x, b.size.y, b.size.z});
  for (int k = 0; k < CASCADES; k++) { if (!casNow[k] || big < CAS_SMALL[k]) continue; bool in = true; for (int a = 0; a < 2 && in; a++) { const float* r = lightRot + a * 3; in = std::fabs(r[0] * c.x + r[1] * c.y + r[2] * c.z - casBox[k][a]) - (std::fabs(r[0]) * e.x + std::fabs(r[1]) * e.y + std::fabs(r[2]) * e.z) < CAS_R[k]; } if (in) m |= 2 << k; }
  return m;
}
static Frame shadowFrame(const Frame& f, int k) {
  Frame s = f; const float* R = lightRot; std::memset(s.proj, 0, sizeof s.proj); std::memset(s.view, 0, sizeof s.view); for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) s.view[c * 4 + r] = R[r * 3 + c]; s.view[12 + r] = -(R[r * 3] * eye.x + R[r * 3 + 1] * eye.y + R[r * 3 + 2] * eye.z); } s.view[15] = 1;
  s.proj[0] = s.proj[5] = 1 / CAS_R[k]; s.proj[10] = 0.5f / CAS_DEPTH; s.proj[12] = -casBox[k][0] / CAS_R[k]; s.proj[13] = -casBox[k][1] / CAS_R[k]; s.proj[14] = 0.5f - casBox[k][2] * 0.5f / CAS_DEPTH; s.proj[15] = 1; s.vp[0] = s.vp[1] = SHADOW_PX; s.vp[2] = s.vp[3] = 1.f / SHADOW_PX; return s;
}
static void set4(int i, float a, float b, float c, float d) { Tr[i][0] = a; Tr[i][1] = b; Tr[i][2] = c; Tr[i][3] = d; }
static float him_[4] = {};
void traceHim(float x, float y, float z, bool on) { him_[0] = x; him_[1] = y; him_[2] = z; him_[3] = on ? 1.f : 0.f; }
/** the day's sky, GP_SKY=fair|broken|cirrus|haze|fog (godot/src/sky_port.cpp picks one when none is asked for); traced-sky.gdshaderinc sk_kind */
TUNE(float, SKY_HAZE_AIR, 2.2f); TUNE(float, SKY_FOG_AIR, 1.8f);   // how much thicker the air is on those days
static int skyKind() { const char* k = std::getenv("GP_SKY"); return !k ? 0 : !std::strcmp(k, "broken") ? 1 : !std::strcmp(k, "cirrus") ? 2 : !std::strcmp(k, "haze") ? 3 : !std::strcmp(k, "fog") ? 4 : 0; }
/** b_tr[] for this frame */
static void traceValues(double time) {
  const Light& L = light_; const float n = std::sqrt(L.toSun[0] * L.toSun[0] + L.toSun[1] * L.toSun[1] + L.toSun[2] * L.toSun[2]); const bool on = topts.on && gridUp && tgrid && !tgrid->coarse.valid.empty();
  set4(0, L.toSun[0] / n, L.toSun[1] / n, L.toSun[2] / n, on ? 1.f : 0.f); set4(1, L.sun[0], L.sun[1], L.sun[2], L.night);
  for (int l = 0; l < 2; l++) { const geo::trace::Rect r = on ? (l ? tgrid->coarse : tgrid->fine).valid : geo::trace::Rect(); set4(2 + l, (float)r.x0, (float)r.z0, (float)r.x1, (float)r.z1); const double c = PROBE_CELL[l]; set4(4 + l, (float)(std::floor(eye.x / c) - 32), (float)(std::floor(-eye.z / c) - 32), (float)c, on && topts.probes ? 1.f : 0.f); }
  for (int k = 0; k < CASCADES; k++) { const float* R = lightRot; const float s[3] = {1 / CAS_R[k], 1 / CAS_R[k], 0.5f / CAS_DEPTH}; float* m = Tr[6 + k * 4]; for (int r = 0; r < 3; r++) { m[r] = R[r * 3] * s[r]; m[4 + r] = R[r * 3 + 1] * s[r]; m[8 + r] = -R[r * 3 + 2] * s[r]; m[12 + r] = -casBox[k][r] * s[r] + (r == 2 ? 0.5f : 0.f); } m[3] = m[7] = m[11] = 0; m[15] = 1; Tr[18][k] = casDrawn[k] ? 2 * CAS_R[k] / SHADOW_PX : 0; }
  set4(19, L.fog * (L.cover > 0.9f ? 1.f : skyKind() == 3 ? SKY_HAZE_AIR : skyKind() == 4 ? SKY_FOG_AIR : 1.f), 1 / L.exposure, (float)std::fmod(time, 3600.0), L.wet); const float dim = 1 - 0.45f * L.cover, sy = std::max(0.f, Tr[0][1]);
  const float cool = std::clamp((1 - L.horizon[2] / std::max(L.horizon[0], 1e-4f)) * std::clamp((0.55f - Tr[0][1]) * 2, 0.f, 1.f) * std::clamp((1 - L.night) * 2.5f, 0.f, 1.f) * 1.7f, 0.f, 1.f) * 0.7f, hl = (0.2126f * L.horizon[0] + 0.7152f * L.horizon[1] + 0.0722f * L.horizon[2]) * 0.72f, shade[3] = {0.80f, 0.94f, 1.62f};   // a low sun's fire is only on its own side (traced-sky.gdshaderinc SK_SHADE)
  for (int c = 0; c < 3; c++) { const float up = 0.55f * L.zenith[c] + 0.45f * (L.horizon[c] + (hl * shade[c] - L.horizon[c]) * cool); Tr[20][c] = up; Tr[21][c] = 0.17f * (L.sun[c] * sy * 0.5f + up * 0.7f); Tr[86][c] = 0.16f * (L.sun[c] * sy * dim + up); }
  Tr[20][3] = L.pour; set4(88, him_[0], him_[1], him_[2], him_[3]);
  if (!topts.probes) for (int c = 0; c < 3; c++) { Tr[20][c] *= STREET_SKY; Tr[21][c] *= STREET_GROUND; }   // no bounce (a phone): the open sky, dimmed to what a street gets of it, so the picture keeps its light
#ifdef __EMSCRIPTEN__
  if (!topts.probes) for (int c = 0; c < 3; c++) { const float w = 1 + ((c == 0 ? NOBOUNCE_R : c == 1 ? NOBOUNCE_G : NOBOUNCE_B) - 1) * (1 - std::clamp(L.night, 0.f, 1.f)); Tr[20][c] *= w; Tr[21][c] *= w; }   // the browser: bare sky made road, gravel and shaded fronts blue; what comes off the houses is warm (measured against the full engine)
#endif
  set4(22, eye.x, eye.y, -eye.z, topts.lean && !topts.mirrors && !topts.probes ? -1.f : (float)topts.mirrors); set4(87, (float)topts.mirrorReach, (float)topts.mirrorSteps, topts.scans ? 1.f : 0.f, std::getenv("ENGINE_GRASS") ? (float)std::atof(std::getenv("ENGINE_GRASS")) : (float)topts.grass); set4(84, L.zenith[0], L.zenith[1], L.zenith[2], std::min(L.cover, 0.999f) + (float)skyKind()); set4(85, L.horizon[0], L.horizon[1], L.horizon[2], (float)std::fmod(time, 36000.0));
  const Vector3 e(eye.x, eye.y, -eye.z); std::vector<std::pair<float, const Lamp*>> q; for (auto& p : lampsNow) { if (!topts.lamps) break; const float d = (Vector3(p.x, p.y, p.z) - e).length(); if (d < 140) q.push_back({d - p.reach, &p}); } const size_t m = std::min(q.size(), (size_t)std::min(MAX_LAMPS, topts.lampsMost)); std::partial_sort(q.begin(), q.begin() + (long)m, q.end(), [](auto& a, auto& b) { return a.first < b.first; }); set4(23, (float)m, (float)topts.glass, (float)skyMore, (float)std::fmod(time, 36000.0));
#ifdef __EMSCRIPTEN__
  if (!topts.probes && topts.lamps && L.night > 0) {   // no probes: a street full of lamps is lit by its own walls; a park with few of them stays dim
    float s[3] = {}; for (auto& [d, p] : q) if (p->reach > 15) { const float r = (d + p->reach) / NIGHT_FILL_FALL, w = std::max(0.f, 1 - (d + p->reach) / 140) / (1 + r * r); s[0] += p->r * w; s[1] += p->g * w; s[2] += p->b * w; }
    const float k = NIGHT_FILL * L.night / (1 + NIGHT_FILL * std::max(s[0], s[1]) / NIGHT_FILL_MOST); for (int c = 0; c < 3; c++) { Tr[20][c] += k * s[c] * NIGHT_FILL_UP; Tr[21][c] += k * s[c] * (2 - NIGHT_FILL_UP); }   // (what looks up sees the dark sky between the walls)
  }
#endif
  float cut = 1e9f; if (topts.lampsMost < MAX_LAMPS) for (size_t i = m; i < q.size(); i++) cut = std::min(cut, q[i].first);   // fewer than there are: the last ones fade, none goes out at once
  for (size_t i = 0; i < m; i++) { const Lamp& p = *q[i].second; set4(TR_LAMP0 + (int)i * 2, p.x, p.y, p.z, p.reach); const float far_ = std::clamp((140 - q[i].first - p.reach) / 40, 0.f, 1.f) * std::clamp((cut - q[i].first) / 6, 0.f, 1.f); set4(TR_LAMP0 + 1 + (int)i * 2, p.r * far_, p.g * far_, p.b * far_, p.globe); }
}
#ifdef __EMSCRIPTEN__
static RT skyTmp;   // WebGL2 has no views of one level, and a texture being drawn into may not be read at all: each smaller sky is drawn aside, then copied in
#define SKY_LEVEL(img, a, b) platformLevels(img, a, b)
#define SKY_ASIDE() { makeRT(skyTmp, SKY_W / 2, SKY_H / 2, HDR, 1, false); p.attachments.colors[0] = skyTmp.att; }
#define SKY_VIEW() sg_apply_viewport(0, 0, w, h, false)
#define SKY_BACK() platformCopyLevel(skyTmp.img, tSky[back].img, i, w, h)
#else
#define SKY_LEVEL(img, a, b)
#define SKY_ASIDE()
#define SKY_VIEW()
#define SKY_BACK()
#endif
static void vpOf(int w, int h) { F.vp[0] = (float)w; F.vp[1] = (float)h; F.vp[2] = 1.f / w; F.vp[3] = 1.f / h; }
/** the sky's picture: the next one is drawn a strip a frame while the last is shown (its clouds are marched through, traced-sky.gdshaderinc: too dear for one frame) */
TUNE(float, SKY_NEW, 0.34f); TUNE(float, SKY_NEW_HURRY, 0.45f);
static void skyPass(double time) {
  static float was[16]; float now[16]; std::memcpy(now, Tr[0], 32); std::memcpy(now + 8, Tr[84], 16); std::memcpy(now + 12, Tr[85], 16); now[3] = now[15] = 0;
  static int strip = 0, late = 0; static bool first = true, hurry = false; const float all = Tr[85][3]; time = std::fmod(time, 36000.0);
  if (std::memcmp(was, now, sizeof now)) { std::memcpy(was, now, sizeof now); if (!hurry) { strip = 0; hurry = true; late = 0; } else late = 1; }   // (light that changes all the time still gets its pictures done)
  const int back = skyFront ^ 1, n = first ? SKY_STRIPS : hurry ? SKY_HURRY : 1; if (!strip) skyBegun[back] = time; Tr[85][3] = (float)skyBegun[back];
  static int nth = 0, kept = 0; const float w = first ? 1.f : std::max(1.f / (kept + 1), hurry ? SKY_NEW_HURRY : SKY_NEW);   // laid over the shown picture: the steps' grain is gone after a few
  if (strip < SKY_STRIPS) {
    sg_pass p{}; p.action.colors[0].load_action = first ? SG_LOADACTION_CLEAR : SG_LOADACTION_LOAD; p.action.colors[0].store_action = SG_STOREACTION_STORE; p.attachments.colors[0] = skyAtt[back][0]; p.label = "sky"; vpOf(SKY_W, SKY_H); sg_begin_pass(&p);
    const int h = SKY_H / SKY_STRIPS; sg_apply_scissor_rect(0, strip * h, SKY_W, n * h, true); blit(canvasShader("skymap"), {HDR, SG_PIXELFORMAT_NONE, 1}, {{"hist", {w, (float)(nth % 1024), 0, 0}}}, {}); sg_end_pass(); strip += n;
  }
  if (strip >= SKY_STRIPS) {
    for (int i = 1; i < SKY_MIPS + skyMore; i++) { sg_pass p{}; p.action = LOAD_NONE(); p.attachments.colors[0] = skyAtt[back][i]; p.label = "sky"; const int w = SKY_W >> i, h = SKY_H >> i; vpOf(w, h); SKY_LEVEL(tSky[back].img, i - 1, i - 1); SKY_ASIDE(); sg_begin_pass(&p); SKY_VIEW(); blit(canvasShader("skydown"), {HDR, SG_PIXELFORMAT_NONE, 1}, {{"px", {0.5f / w, 0.5f / h, i > 3 + skyMore ? 2.f : 1.f, 0}}}, {{"src", skyLvl[back][i - 1]}}); sg_end_pass(); SKY_BACK(); }
    SKY_LEVEL(tSky[back].img, 0, SKY_MIPS + skyMore - 1);
    skyFront = back; strip = 0; first = false; nth++; kept++; hurry = late; late = 0;
  }
  Tr[85][3] = all; Tr[86][3] = (float)std::max(0.0, time - skyBegun[skyFront]);
}
static void probePass() {
  const bool fresh = !probe[0].img.id; for (auto& r : probe) makeRT(r, PROBE_W, PROBE_H, HDR, 1, false);
  if (fresh) for (auto& r : probe) { sg_pass p{}; p.action.colors[0].load_action = SG_LOADACTION_CLEAR; p.action.colors[0].store_action = SG_STOREACTION_STORE; p.attachments.colors[0] = r.att; sg_begin_pass(&p); sg_end_pass(); }   // (always there: a draw whose texture is missing is not drawn at all)
  if (Tr[0][3] < 0.5f || !topts.probes || dbg[7]) return; if (!dbg[10] && !fresh && frameNo % 2) return;   // (in turns with the second ring of shadow)
  const int to = probeAt ^ 1; vpOf(PROBE_W, PROBE_H); sg_pass p{}; p.action = LOAD_NONE(); p.attachments.colors[0] = probe[to].att; p.label = "bounced light"; sg_begin_pass(&p);
  blit(canvasShader("traceprobe"), {HDR, SG_PIXELFORMAT_NONE, 1}, {{"old0", {probeOld[0], probeOld[1], probeOld[2], probeOld[3]}}, {"step_", {(float)((dbg[10] ? frameNo : frameNo / 2) % 4096), (float)PROBE_EVERY, (float)PROBE_RAYS, (float)PROBE_KEEP}}}, {{"was", probe[probeAt].tex}}); sg_end_pass(); probeAt = to;
  probeOld[0] = Tr[4][0]; probeOld[1] = Tr[4][1]; probeOld[2] = Tr[5][0]; probeOld[3] = Tr[5][1];
}
static void eyePass(sg_view picture) {
  for (auto& r : eyeRT) if (!r.img.id) { makeRT(r, 1, 1, HDR, 1, false); sg_pass p{}; p.action.colors[0].load_action = SG_LOADACTION_CLEAR; p.action.colors[0].store_action = SG_STOREACTION_STORE; p.attachments.colors[0] = r.att; sg_begin_pass(&p); sg_end_pass(); }
  const int to = eyeAt ^ 1; vpOf(1, 1); sg_pass p{}; p.action = LOAD_NONE(); p.attachments.colors[0] = eyeRT[to].att; p.label = "eye"; sg_begin_pass(&p); const float E = light_.exposure, k = EYE_KEY * (1 - 0.55f * light_.night); blit(canvasShader("exposure"), {HDR, SG_PIXELFORMAT_NONE, 1}, {{"k", {k, E * EYE_LEAST, E * (EYE_MOST + (EYE_MOST_NIGHT - EYE_MOST) * light_.night), EYE_RATE}}, {"hi", {EYE_BRIGHT, E * EYE_BRIGHT_LEAST, std::min(1.f, std::max(light_.night, light_.wet * EYE_BRIGHT_WET)), E}}}, {{"src", picture}, {"was", eyeRT[eyeAt].tex}}); sg_end_pass(); eyeAt = to;
}
