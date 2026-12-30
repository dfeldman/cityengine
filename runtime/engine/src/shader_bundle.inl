// engine/shader_bundle.inl — the shaders' texts of this backend, as tools/bake_shaders.py packed them: the file, its light first part, single parts of the rest. Part of render.cpp, namespace eng.
static std::string& bundleText() { static auto& t = *new std::string; return t; }   // the file (55 MB), where it cannot be mapped
/** the file as pages of the disk: they cost no memory of ours, the system lets them go and reads them again. Empty: read it instead. (A new bake puts a new file in its place, so a mapped one never changes; an old map stays: shaders under way may point into it) */
static std::string_view bundleMap(const std::string& p) {
#ifdef __EMSCRIPTEN__
  return {};
#else
  const int fd = ::open(p.c_str(), O_RDONLY); if (fd < 0) return {}; struct ::stat sb; void* m = ::fstat(fd, &sb) == 0 && sb.st_size > 0 ? ::mmap(nullptr, (size_t)sb.st_size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED; ::close(fd);
  return m == MAP_FAILED ? std::string_view() : std::string_view((const char*)m, (size_t)sb.st_size);
#endif
}
static std::unordered_map<std::string, std::string_view>& bundle() { static auto& b = *new std::unordered_map<std::string, std::string_view>; return b; }   // key -> json text of the entry
static std::unordered_map<uint64_t, GpuShader*> shaders; static std::string bundlePath; static bool canBake = false; static int nextShader = 1, nextMat = 1; static std::vector<std::string> missed;
static sg_buffer defBuf, quadBuf, streamBuf; static size_t streamCap = 0; static std::vector<uint8_t> stream; static Ref<Texture2D> white, black, whiteArr;
static int64_t frameNo = 0;

static std::string hex(uint64_t k) { char b[20]; std::snprintf(b, sizeof b, "%016llx", (unsigned long long)k); return b; }
static bool splitBundle(const std::string_view T, std::unordered_map<std::string, std::string_view>& to) {
  size_t i = T.find("\"shaders\": ["); if (i == std::string::npos) return false; i += 12; int d = 0; bool q = false; size_t at = 0;
  for (; i < T.size(); i++) { const char c = T[i]; if (q) { if (c == '\\') i++; else if (c == '"') q = false; continue; } if (c == '"') q = true; else if (c == '{') { if (d++ == 0) at = i; } else if (c == '}') { if (--d == 0) { const std::string_view e = T.substr(at, i - at + 1); const size_t k = e.rfind("\"key\": \""); to[std::string(e.substr(k + 8, 16))] = e; } } else if (c == ']' && d == 0) break; }
  return true;
}
#ifdef __EMSCRIPTEN__
// Two bundles (tools/lite_shaders.py): the first, small, with light texts of the big shaders, is read at the start; the whole one by a thread of its own once the picture is up.
struct RestBundle { std::string text; std::unordered_map<std::string, std::string_view> all; std::atomic<int> state{0}; };   // 0 no first bundle was found or not begun, 1 on its way, 2 read, 3 in use
static RestBundle& restB() { static auto& r = *new RestBundle; return r; }
static bool firstOnly = false; struct FullShader { uint64_t key; int ms; }; static std::vector<FullShader> fulls; static std::vector<uint64_t> lacking;   // light ones in use; those the first bundle does not know
static void restStart() { auto& r = restB(); if (!firstOnly || r.state) return; r.state = 1; std::thread([] { auto& r = restB(); std::string p = bundlePath; p.replace(p.rfind(".json"), 5, "-rest.json"); if (!geo::datafs::read(p, r.text)) geo::datafs::read(bundlePath, r.text); splitBundle(r.text, r.all); r.state = 2; }).detach(); }
static void restTake() { auto& r = restB(); if (r.state != 2) return; r.state = 3; for (auto& e : r.all) bundle().insert(e); std::fprintf(stderr, "engine: all %d shaders are here, %d light ones in use, %d were lacking\n", (int)r.all.size(), (int)fulls.size(), (int)lacking.size()); }
/** Phone: the whole texts are 125 MB unpacked, for one shader that lacks. It takes that shader's part instead (tools/lite_shaders.py: 256 of them, by the key's first two letters), on one thread, and keeps nothing */
struct RestParts { std::mutex mu; std::vector<uint64_t> want; std::vector<std::pair<uint64_t, std::string>> got; bool busy = false; std::unordered_set<uint64_t> tried; };
static RestParts& restP() { static auto& r = *new RestParts; return r; }
static std::string partOf(const std::string& k) { std::string p = bundlePath, t; p.replace(p.rfind(".json"), 5, "-rest/" + k.substr(0, 2) + ".json"); std::unordered_map<std::string, std::string_view> m; if (geo::datafs::read(p, t)) splitBundle(t, m); const auto e = m.find(k); return e == m.end() ? std::string() : std::string(e->second); }
static void partStart(uint64_t key) {
  auto& r = restP(); std::lock_guard<std::mutex> l(r.mu); r.want.push_back(key); if (r.busy) return; r.busy = true;
  std::thread([] { auto& r = restP(); for (;;) { uint64_t k; { std::lock_guard<std::mutex> l(r.mu); if (r.want.empty()) { r.busy = false; return; } k = r.want.back(); r.want.pop_back(); } std::string t = partOf(hex(k)); std::lock_guard<std::mutex> l(r.mu); r.got.push_back({k, std::move(t)}); } }).detach();
}
#endif
static bool loadBundle() {   // one entry a line would be simpler to split, but json.dump writes one line: split at the depth-1 objects
  std::string t; const std::string_view onDisk = bundleMap(bundlePath);
#ifdef __EMSCRIPTEN__
  { std::string p = bundlePath; if (p.size() > 5) p.replace(p.size() - 5, 5, "-first.json"); static const char* all = std::getenv("ENGINE_FULL"); if (!all && geo::datafs::read(p, t)) firstOnly = true; }   // ENGINE_FULL=1: as before
#endif
  if (onDisk.empty() && t.empty() && !geo::datafs::read(bundlePath, t)) { std::ifstream f(bundlePath, std::ios::binary);
#ifdef ENGINE_REPO
    if (!f) f.open(std::string(ENGINE_REPO "/runtime/build/shaders/") + platformSlang() + ".json", std::ios::binary);
#endif
    std::stringstream b; b << f.rdbuf(); t = b.str(); }   // (the bundle is part of the game: packs alone do not hold it)
  if (t.empty() && onDisk.empty()) { std::string e = "engine: no shader bundle " + bundlePath + "\n"; std::fputs(e.c_str(), stderr); return false; }
  bundle().clear(); bundleText().swap(t); std::string().swap(t); return splitBundle(onDisk.empty() ? std::string_view(bundleText()) : onDisk, bundle());
}
static const std::string* nm(const std::string& s) { return StringName(s.c_str()).p; }
