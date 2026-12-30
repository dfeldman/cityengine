// engine/shaders.inl — a shader from its text: made at once or aside (the browser), the whole text in place of the light one, those that lack, reload in development. Part of render.cpp, namespace eng.
// ---- shaders ------------------------------------------------------------------------------------------------------------------------
static sg_view matView(const std::string& n); static void vpOf(int w, int h);
static sg_sampler samplerOf(bool nearest, bool mip, bool aniso, bool repeat) {
  static std::unordered_map<int, sg_sampler> c; const int k = nearest | mip << 1 | aniso << 2 | repeat << 3; auto it = c.find(k); if (it != c.end()) return it->second;
  sg_sampler_desc d{}; d.min_filter = d.mag_filter = nearest ? SG_FILTER_NEAREST : SG_FILTER_LINEAR; d.mipmap_filter = nearest ? SG_FILTER_NEAREST : SG_FILTER_LINEAR; d.max_lod = mip ? 1000.f : 0.f; d.min_lod = 0; d.wrap_u = d.wrap_v = d.wrap_w = repeat ? SG_WRAP_REPEAT : SG_WRAP_CLAMP_TO_EDGE; if (aniso && mip && !nearest) d.max_anisotropy = 4;
  if (!mip) d.max_lod = 0.001f; return c[k] = sg_make_sampler(&d);
}
#ifdef __EMSCRIPTEN__
static std::unordered_map<uint64_t, uint64_t>& lateShaders() { static auto& m = *new std::unordered_map<uint64_t, uint64_t>; return m; }   // shader key -> the program being compiled aside
#endif
#ifdef __EMSCRIPTEN__
static std::unordered_set<uint64_t>& asked() { static auto& m = *new std::unordered_set<uint64_t>; return m; }   // those of them the picture lacks
#endif
/** the text of one stage; "=KEY": the same as that shader's (tools/lite_shaders.py writes each text once) */
static std::string textOf(const geo::Json& j, const char* stage) {
  const std::string& t = j[stage].s; if (t.empty() || t[0] != '=') return t;
  const auto e = bundle().find(t.substr(1)); return e == bundle().end() ? std::string() : geo::Json::parse(std::string(e->second))[stage].s;
}
/** aside (the web): only start compiling; its number, 0: cannot. made: the program itself, for a shader named before (shaderReal) */
static GpuShader* makeShader(const std::string& text, uint64_t* aside = nullptr, Program** made = nullptr) {
  const geo::Json j = geo::Json::parse(text); GpuShader* g = new GpuShader(); g->id = nextShader++;
  const std::string vsText = textOf(j, "vs"), fsText = textOf(j, "fs");
#ifndef __EMSCRIPTEN__
  g->text = textHash(text);   // (reloadShaders compares)
#endif
  sg_shader_desc d{}; const geo::Json &y = j["y"], &m = j["mode"]; g->keep.reserve(128);
  auto keep = [&](const std::string& s) { g->keep.push_back(s); return g->keep.back().c_str(); }; auto stage = [](const std::string& s) { return s[0] == 'v' ? SG_SHADERSTAGE_VERTEX : SG_SHADERSTAGE_FRAGMENT; }; auto I = [](const geo::Json& v) { return v.type == geo::Json::Str ? std::atoi(v.s.c_str()) : (int)v.n; };
  d.vertex_func.source = vsText.c_str(); d.fragment_func.source = fsText.c_str(); const bool msl = sg_query_backend() != SG_BACKEND_GLES3 && sg_query_backend() != SG_BACKEND_GLCORE; d.vertex_func.entry = d.fragment_func.entry = msl ? "main0" : "main";
  if (msl && (made || !LAZY)) for (auto [f, n] : {std::pair{&d.vertex_func, "vs"}, {&d.fragment_func, "fs"}}) {
    const std::string_view l = libOf(j[n].s); if (!l.empty()) { f->source = nullptr; f->bytecode = {l.data(), l.size()}; }
  }
  if (msl && coldTag() && d.fragment_func.source) { d.vertex_func.source = keep(coldText(vsText)); d.fragment_func.source = keep(coldText(fsText)); d.vertex_func.entry = d.fragment_func.entry = keep(std::string("main0") + coldTag()); }
  static const std::map<std::string, int> SEM{{"POS", 0}, {"NRM", 1}, {"COL", 2}, {"UV", 3}, {"UV2", 4}, {"CUS0", 5}, {"CUS1", 6}, {"CUS2", 7}, {"BONES", 8}, {"WEIGHTS", 9}, {"M0", 10}, {"M1", 11}, {"M2", 12}, {"ICOL", 13}, {"ICUS", 14}, {"FSQ", 15}};
  static const char* GLSL[] = {"a_pos", "a_nrm", "a_col", "a_uv", "a_uv2", "a_cus0", "a_cus1", "a_cus2", "a_bones", "a_weights", "i_m0", "i_m1", "i_m2", "i_col", "i_cus", "a_pos"};
  for (size_t i = 0; i < j["attrs"].a.size(); i++) { const int s = SEM.at(j["attrs"][i].s); g->attrs.push_back(s); d.attrs[i].glsl_name = GLSL[s]; d.attrs[i].base_type = SG_SHADERATTRBASETYPE_FLOAT; }
  for (auto& e : y["ubs"].o) {
    const int slot = I(e.second["slot"]); auto& u = d.uniform_blocks[slot]; u.stage = stage(e.second["stage"].s); u.size = (uint32_t)I(e.second["size"]); u.layout = SG_UNIFORMLAYOUT_STD140; u.msl_buffer_n = (uint8_t)I(e.second["msl_buffer_n"]);
    if (!msl) { u.glsl_uniforms[0].type = SG_UNIFORMTYPE_FLOAT4; u.glsl_uniforms[0].array_count = (uint16_t)I(e.second["u_array_count"]); u.glsl_uniforms[0].glsl_name = keep(e.second["u_glsl_name"].s); }
    if (slot == 0) g->frameVs = true; if (slot == 1) g->frameFs = true; if (slot == 5) g->trace = true;
  }
  for (auto& u : j["ubs"].a) { Block b; b.slot = I(u["slot"]); b.size = I(u["size"]); for (auto& q : u["members"].a) { Member mm; mm.name = nm(q["name"].s); mm.n = I(q["n"]); mm.off = I(q["off"]); mm.count = I(q["count"]); for (auto& v : q["dv"].a) mm.dv.push_back((float)v.n); b.m.push_back(mm); } g->blocks.push_back(std::move(b)); }
  for (auto& t : j["texs"].a) { TexSlot s; s.name = nm(t["name"].s); s.slot = I(t["slot"]); s.array = t["array"].b; s.nearest = t["nearest"].b; s.screen = t["screen"].b; s.black = t["black"].b; s.eng = t["eng"].b; g->texs.push_back(s); }
  for (auto& e : y["views"].o) { auto& v = d.views[I(e.second["slot"])].texture; v.stage = stage(e.second["stage"].s); v.image_type = e.second["type"].s == "array" ? SG_IMAGETYPE_ARRAY : SG_IMAGETYPE_2D; v.sample_type = e.second["sample_type"].s == "uint" ? SG_IMAGESAMPLETYPE_UINT : e.second["sample_type"].s == "depth" ? SG_IMAGESAMPLETYPE_DEPTH : e.second["sample_type"].s == "unfilterable_float" ? SG_IMAGESAMPLETYPE_UNFILTERABLE_FLOAT : SG_IMAGESAMPLETYPE_FLOAT; v.msl_texture_n = (uint8_t)I(e.second["msl_texture_n"]); }
  for (auto& e : y["smps"].o) { auto& s = d.samplers[I(e.second["slot"])]; s.stage = stage(e.second["stage"].s); s.sampler_type = e.second["sampler_type"].s == "comparison" ? SG_SAMPLERTYPE_COMPARISON : e.second["sampler_type"].s == "nonfiltering" ? SG_SAMPLERTYPE_NONFILTERING : SG_SAMPLERTYPE_FILTERING; s.msl_sampler_n = (uint8_t)I(e.second["msl_sampler_n"]); }
  for (size_t i = 0; i < y["pairs"].a.size(); i++) { const geo::Json& e = y["pairs"][i]; auto& p = d.texture_sampler_pairs[I(e["slot"])]; p.stage = stage(e["stage"].s); p.view_slot = (uint8_t)I(e["view_slot"]); p.sampler_slot = (uint8_t)I(e["sampler_slot"]); if (!msl) p.glsl_name = keep(e["glsl_name"].s); }
  for (auto& s : j["smps"].a) if (s["cmp"].b) g->smps.push_back({I(s["slot"]), sg_sampler{0}}); else g->smps.push_back({I(s["slot"]), samplerOf(s["nearest"].b, s["mip"].b, s["aniso"].b, s["repeat"].b)});
  for (auto& c : m["cuts"].a) g->cuts.push_back({(float)c[(size_t)0].n, (float)c[1].n, (float)c[2].n, (float)c[3].n}); g->up = m["up"].b; g->canvas = m["canvas"].b; g->shadow = m["shadow"].b; g->trans = m["trans"].b; g->zwrite = m["zwrite"].b; g->ztest = m["ztest"].b; g->skin = m["skin"].b; g->cull = m["cull"].s == "back" ? 1 : m["cull"].s == "front" ? 2 : 0; g->blend = m["blend"].s == "add" ? 1 : m["blend"].s == "mul" ? 2 : 0;
  if (m["stencil"].type == geo::Json::Obj) { const geo::Json& s = m["stencil"]; g->stencil = true; g->stRead = s["read"].b; g->stWrite = s["write"].b; g->stRef = I(s["ref"]); static const std::map<std::string, sg_compare_func> C{{"always", SG_COMPAREFUNC_ALWAYS}, {"equal", SG_COMPAREFUNC_EQUAL}, {"not_equal", SG_COMPAREFUNC_NOT_EQUAL}, {"less", SG_COMPAREFUNC_LESS}, {"greater", SG_COMPAREFUNC_GREATER}, {"less_or_equal", SG_COMPAREFUNC_LESS_EQUAL}, {"greater_or_equal", SG_COMPAREFUNC_GREATER_EQUAL}}; auto it = C.find(s["cmp"].s); g->stCmp = it == C.end() || !g->stRead ? SG_COMPAREFUNC_ALWAYS : it->second; }
  const std::string label = j["key"].s; d.label = label.c_str(); g->chars = (double)fsText.size();
  const uint64_t hash = programHash(vsText, fsText);
#ifdef __EMSCRIPTEN__
  if (aside && !programShared(hash)) { *aside = platformProgramStart(d.vertex_func.source, d.fragment_func.source); if (*aside) { delete g; return nullptr; } }
#endif
  if (LAZY && !made) { g->ok = true; g->keep.clear(); return g; }
  const double shT = eng::wallS(); g->prog = programMake(d, hash); g->sh = g->prog->sh; if (made) *made = g->prog; if (g->prog->users == 1) { static double sum = 0; static int n = 0; const double t = eng::wallS() - shT; sum += t; shaderLog("shader", label.c_str(), t * 1000, fsText.size()); n++; slow.shader += t * 1000; slow.shaders++; static const bool say = std::getenv("GP_STUDIO") || std::getenv("GP_STUDIO_TILE") || std::getenv("GP_PROFILE"); if (say && t > 1) std::printf("STUDIO shader %s took %.1f s to compile; %d shaders, %.1f s so far\n", label.c_str(), t, n, sum); } g->ok = sg_query_shader_state(g->sh) == SG_RESOURCESTATE_VALID; if (!g->ok) std::fprintf(stderr, "engine: shader %s failed\n", label.c_str());
  g->keep.clear(); return g;
}
/** the program of a shader that was only named so far */
static bool shaderReal(GpuShader* g) {
  if (g->prog || !g->ok) return g->ok;
  const auto e = bundle().find(hex(g->key)); Program* p = nullptr; if (e != bundle().end()) delete makeShader(std::string(e->second), nullptr, &p);
  g->prog = p; g->ok = p && sg_query_shader_state(p->sh) == SG_RESOURCESTATE_VALID; if (p) g->sh = p->sh; return g->ok;
}
static int shaderGen = 0;   // (reloadShaders: materials look their shader up again)
static uint64_t fnv(const std::string& s) { uint64_t h = 1469598103934665603ull; for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; } return h; }
static bool shaderNow = false;   // (the web: compile at once, the page waits: what draws the whole picture)
static GpuShader* shaderOf(const std::string& code, uint64_t key) {
  auto it = shaders.find(key);
#ifdef __EMSCRIPTEN__
  if (shaderNow && it != shaders.end() && lateShaders().erase(key)) { asked().erase(key); GpuShader* g = makeShader(std::string(bundle().find(hex(key))->second)); g->key = key; *it->second = std::move(*g); }
#endif
  if (it != shaders.end()) {
#ifdef __EMSCRIPTEN__
    if (!it->second->ok && lateShaders().count(key)) asked().insert(key);
#endif
    return it->second; }
  const auto e = bundle().find(hex(key));
#ifdef __EMSCRIPTEN__
  if (geo::memcap::tiny && e == bundle().end() && firstOnly && restP().tried.insert(key).second) {
    std::fprintf(stderr, "engine: shader %s is not in the first bundle\n", hex(key).c_str()); if (!shaderNow) { lacking.push_back(key); partStart(key); GpuShader* g = new GpuShader(); g->key = key; return shaders[key] = g; }
    if (const std::string t = partOf(hex(key)); !t.empty()) { GpuShader* g = makeShader(t); g->key = key; return shaders[key] = g; } }
  if (!geo::memcap::tiny && e == bundle().end() && firstOnly && restB().state < 3) {   // it comes with the whole bundle: until then its things are not drawn; what draws the whole picture is waited for
    std::fprintf(stderr, "engine: shader %s is not in the first bundle\n", hex(key).c_str()); restStart(); if (!shaderNow) { lacking.push_back(key); GpuShader* g = new GpuShader(); g->key = key; return shaders[key] = g; }
    while (restB().state < 2) std::this_thread::sleep_for(std::chrono::milliseconds(2)); restTake(); return shaderOf(code, key); }
#endif
  if (e == bundle().end()) {
    stats.missingShaders++; std::fprintf(stderr, "engine: shader %s is not in the bundle\n", hex(key).c_str());
    if (canBake) { std::ofstream f(geo::datafs::root() + "/runtime/engine/shaders/variants/" + hex(key) + ".gdshader", std::ios::binary); f << code; missed.push_back(hex(key)); }
#ifdef __EMSCRIPTEN__
    else if (std::getenv("ENGINE_COLLECT")) platformPutShader(hex(key), code);
#endif
#ifdef ENGINE_IOS   // a phone cannot bake: it leaves the code in its Documents (tools/phone.sh shaders fetches, splits)
    { static std::set<uint64_t> said; if (said.insert(key).second) { std::ofstream f(platformDocs() + "/shaders.txt", std::ios::binary | std::ios::app); f << "\n//////// " << hex(key) << "\n" << code; } }
#endif
    return shaders[key] = new GpuShader();
  }
#ifdef __EMSCRIPTEN__
  { uint64_t id = 0; static const bool say = std::getenv("ENGINE_WARMLOG") != nullptr; if (say) std::fprintf(stderr, "WARM %s\n", hex(key).c_str()); GpuShader* g = shaderNow || lateShaders().count(key) ? makeShader(std::string(e->second)) : makeShader(std::string(e->second), &id); if (!g) { lateShaders()[key] = id; asked().insert(key); g = new GpuShader(); } g->key = key; return shaders[key] = g; }
#endif
  GpuShader* g = makeShader(std::string(e->second)); g->key = key; return shaders[key] = g;
}
#ifdef __EMSCRIPTEN__
static int64_t heldAt = -9;   // the last picture that left things out (firstDraw)
int shadersLate() { return (int)asked().size() + (frameNo - heldAt < 3 ? 1 : 0); }
/** the whole texts take the place of the light ones while riding: one at a time, the cheap first, compiled aside; the first draw with each still holds the page (the browser makes the machine code there), so a dear one is followed by a long rest */
TUNE(double, FULL_MOST_MS, 260);   // a whole text whose first draw holds the page longer waits for a quiet moment (eng::quiet: standing, a map or menu open, the loading screen)
TUNE(double, QUIET_MOST_MS, 300);   // (dearer ones never come: tools/lite_shaders.py STAY_MS, their light text is made to be looked at) and these for one where nothing moves (eng::quiet = 2: a map, a menu, the loading screen)
static int keptLight = 0;
static void swapIn(uint64_t key, GpuShader* g) { GpuShader* o = shaders[key]; programDrop(o->prog); g->key = key; *o = std::move(*g); delete g; }
static void fullStep(double t, bool& any) {
  constexpr double AFTER_S = 6, GAP_S = 1.5, REST = 0.04;   // after the last thing the picture lacked; between two; holds are at most this share of the time
  static double calm = 0, next = 0, sum = 0; static FullShader at{0, 0}; static uint64_t id = 0; static int done = 0; if (!asked().empty() || !lateShaders().empty()) { calm = t; return; } if (!done && !at.key && !calm) calm = t;
  if (geo::memcap::tiny) {   // (Phone: the lacking ones as their parts come, one a picture; the light ones stay)
    std::pair<uint64_t, std::string> q{0, ""}; { auto& r = restP(); std::lock_guard<std::mutex> l(r.mu); if (r.got.empty()) return; q = std::move(r.got.back()); r.got.pop_back(); }
    lacking.erase(std::remove(lacking.begin(), lacking.end(), q.first), lacking.end()); if (q.second.empty()) { std::fprintf(stderr, "engine: shader %s is not in the bundle\n", hex(q.first).c_str()); return; }
    uint64_t p = 0; if (GpuShader* g = makeShader(q.second, &p)) { g->key = q.first; *shaders[q.first] = std::move(*g); any = true; } else lateShaders()[q.first] = p; return; }
  if (restB().state == 0 && t - calm > 1 && streetUp && !fulls.empty()) restStart(); restTake(); if (restB().state != 3) return;
  if (!lacking.empty()) { for (int n = 0; n < 4 && !lacking.empty(); n++) { const uint64_t k = lacking.back(); lacking.pop_back(); const auto e = bundle().find(hex(k)); if (e == bundle().end()) { std::fprintf(stderr, "engine: shader %s is not in the bundle\n", hex(k).c_str()); continue; } uint64_t p = 0; if (GpuShader* g = makeShader(std::string(e->second), &p)) { g->key = k; *shaders[k] = std::move(*g); any = true; } else lateShaders()[k] = p; } return; }
  if (t - calm < AFTER_S) return;
  if (!at.key) { if (t < next || fulls.empty()) return; const auto b = std::min_element(fulls.begin(), fulls.end(), [](auto& a, auto& c) { return a.ms < c.ms; }); if (b->ms > (eng::quiet > 1 ? 1e9 : eng::quiet ? (double)QUIET_MOST_MS : (double)FULL_MOST_MS)) return; at = *b; fulls.erase(b); const auto e = restB().all.find(hex(at.key)); if (e == restB().all.end()) { at.key = 0; return; }
    id = 0; if (GpuShader* g = makeShader(std::string(e->second), &id)) { swapIn(at.key, g); any = true; id = 0; } }
  if (id && !platformProgramDone(id)) return;
  if (id) { GpuShader* g = makeShader(std::string(restB().all.find(hex(at.key))->second)); swapIn(at.key, g); any = true; }
  std::fprintf(stderr, "engine: whole %s, %d ms expected%s\n", hex(at.key).c_str(), at.ms, eng::quiet ? ", quiet" : ""); next = t + (eng::quiet ? 0.7 : std::max(GAP_S, at.ms * 0.001 / REST)); done++; sum += at.ms; at.key = 0; if (fulls.empty()) std::fprintf(stderr, "engine: %d whole shaders in the place of light ones, %d of them dear\n", done, keptLight);
}
/** each frame: those the browser has finished come into use (an empty one stood for them: their things were not drawn). At the start those of shaders/warm.txt are begun, before anything asks */
static void shadersPoll() {
  static bool warm = false; static std::vector<std::string> ahead; static size_t begun = 0; if (!warm) { warm = true; std::string t, k; if (geo::datafs::read(geo::datafs::root() + "/runtime/engine/shaders/warm.txt", t)) { std::istringstream s(t); while (s >> k) ahead.push_back(k); } }
  constexpr size_t AT_ONCE = 16;   // (no more: what the picture needs now would wait behind them all, 7 s the first time)
  for (; begun < ahead.size() && lateShaders().size() < AT_ONCE; begun++) { const uint64_t key = std::strtoull(ahead[begun].c_str(), nullptr, 16); const auto e = bundle().find(ahead[begun]); if (e == bundle().end() || shaders.count(key)) continue; uint64_t id = 0; if (GpuShader* g = makeShader(std::string(e->second), &id)) { g->key = key; shaders[key] = g; } else { lateShaders()[key] = id; shaders[key] = new GpuShader(); } }
  constexpr double MOST_S = 0.012; const double t0 = eng::wallS(); bool any = false; auto& late = lateShaders(); static double first = 0; static size_t most = 0; if (late.size() > most) most = late.size(); if (!late.empty() && !first) first = t0;
  for (auto it = late.begin(); it != late.end() && eng::wallS() - t0 < MOST_S;) { if (!platformProgramDone(it->second)) { ++it; continue; } const uint64_t key = it->first; it = late.erase(it); asked().erase(key); GpuShader* g = makeShader(std::string(bundle().find(hex(key))->second)); g->key = key; GpuShader* old = shaders[key]; if (old) *old = std::move(*g); any = true;
    if (firstOnly) { const std::string_view s = bundle().find(hex(key))->second; const size_t l = s.rfind("\"lite\": "); if (l != s.npos && l + 60 > s.size()) { const int ms = std::atoi(std::string(s.substr(l + 8, 8)).c_str()); fulls.push_back({key, ms}); if (ms > FULL_MOST_MS) keptLight++; } } }
  if (firstOnly) fullStep(t0, any);
  if (any) shaderGen++; if (late.empty() && first) { std::fprintf(stderr, "engine: up to %d shaders compiled aside in %.1f s\n", (int)most, t0 - first); first = 0; most = 0; }
}
#else
int shadersLate() { return frameNo - pipesHeld < 3 ? 1 : 0; }
#endif
/** development: bake what this run asked for and lacked, then carry on */
#ifdef ENGINE_IOS
static void bakeMissed() {}   // (a phone cannot start a program)
#else
static void bakeMissed() {
  if (missed.empty()) return; static std::unordered_set<std::string> tried; bool fresh = false; std::string keys; for (auto& k : missed) if (tried.insert(k).second) { fresh = true; keys += (keys.empty() ? "" : ",") + k; } missed.clear(); if (!fresh) return;   // (one that will not bake is asked for once, not every frame)
  std::fputs("engine: baking the missing shaders\n", stderr);
  if (std::system(("python3 '" + geo::datafs::root() + "/runtime/engine/tools/bake_shaders.py' --add " + keys + " 1>&2").c_str()) != 0) std::fputs("engine: the bake reported failures\n", stderr);
  if (loadBundle()) for (auto it = shaders.begin(); it != shaders.end();) { if (!it->second->ok) { stats.missingShaders--; it = shaders.erase(it);   /* (the placeholder stays: shaders and materials still point at it) */ } else ++it; }
}
#endif
static GpuShader* canvasShader(const char* file) { static std::map<std::string, GpuShader*> c; GpuShader*& g = c[file]; if (!g || !g->ok) { const std::string t = std::string("#include \"res://engine/") + file + ".gdshader\"\n"; shaderNow = true; g = shaderOf(t, fnv(t)); shaderNow = false; } return g; }

/** development: the shader files as they are on disk now, in the running game */
int reloadShaders() {
#ifdef ENGINE_IOS
  return 0;
#else
  if (std::system(("python3 '" + geo::datafs::root() + "/runtime/engine/tools/bake_shaders.py' --slang " + platformSlang() + " 1>&2").c_str()) != 0) std::fputs("engine: the bake reported failures\n", stderr);
  if (!loadBundle()) return -1; int n = 0;
  for (auto& q : shaders) { const auto e = bundle().find(hex(q.first)); if (e == bundle().end() || q.second->text == textHash(std::string(e->second))) continue;
    GpuShader* g = makeShader(std::string(e->second)); g->key = q.first; if (q.second->prog && !shaderReal(g)) { programDrop(g->prog); delete g; continue; } programDrop(q.second->prog);
    *q.second = std::move(*g); delete g; n++; }
  shaderGen++; return n;
#endif
}
