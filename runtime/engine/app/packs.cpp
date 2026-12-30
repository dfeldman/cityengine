// app/packs.cpp — see packs.hpp
#include "packs.hpp"
#include <dirent.h>
#include <sys/stat.h>
#include <algorithm>
#include <cstdio>
#include "app.hpp"
#include "datafs.hpp"
#include "json.hpp"
#include "platform.hpp"
#include "render.hpp"
namespace app::packs {
const char* const INDEX_URL = "https://dash.dfeldman.org/packs/index.json";   // from an id to the file named by its content (bakery/bake publish); without an answer: no packs, as before
constexpr int REQUIRES_DEPTH = 8, FORMAT = 1;
struct Pack { std::string id, version, url, sha256; int64_t bytes = 0; };
struct Zip { std::string file, id, version, kind, city; };
static enum { IDLE, INDEX, PACK } stage = IDLE; static std::string indexUrl, said; static bool good = false; static std::vector<std::string> wanted; static std::vector<Pack> queue; static size_t at = 0; static std::shared_ptr<Download> dl;
std::string dir() { return eng::userDir() + "/packs"; }
static void zipsIn(const std::string& dir, std::vector<Zip>& v) {
  DIR* d = ::opendir(dir.c_str()); if (!d) return;
  while (dirent* e = ::readdir(d)) {
    const std::string n = e->d_name; if (n.size() < 5 || n.compare(n.size() - 4, 4, ".zip")) continue; geo::datafs::Pack p; std::string err; Zip z; z.file = dir + "/" + n; if (!p.open(z.file, err)) { std::fprintf(stderr, "packs: %s\n", err.c_str()); continue; }
    z.id = p.id; try { const geo::Json m = geo::Json::parse(p.manifest); z.version = m["version"].s; z.kind = m["kind"].s; z.city = m["city"].s; } catch (...) {} v.push_back(z);
  }
  ::closedir(d);
}
static std::vector<Zip> zips() {
  std::vector<Zip> v; zipsIn(dir(), v);
#ifdef ENGINE_IOS
  zipsIn(platformDocs(), v);   // (put there over the cable: tools/phone.sh data)
#endif
  auto rank = [](const Zip& z) { return z.kind == "shared" ? 0 : z.kind == "basic" ? 1 : 2; }; std::sort(v.begin(), v.end(), [&](const Zip& a, const Zip& b) { return rank(a) != rank(b) ? rank(a) < rank(b) : a.id < b.id; }); return v;
}
std::vector<std::string> installed() { std::vector<std::string> v; for (auto& z : zips()) v.push_back(z.file); return v; }
std::string installedText() { std::string t; for (auto& z : zips()) t += (t.empty() ? "" : ", ") + z.id + " " + z.version; return t.empty() ? "none" : t; }
bool haveCity(const std::string& c) { for (auto& z : zips()) if (z.kind == "basic" && z.city == c) return true; return false; }
bool busy() { return stage != IDLE; } bool ok() { return good; }
static void done(bool g, const std::string& m) { stage = IDLE; good = g; said = m; dl.reset(); }
std::string message() {
  if (stage != PACK || !dl) return said; double all = 0, have = (double)dl->bytes; for (size_t i = 0; i < queue.size(); i++) { all += (double)queue[i].bytes; if (i < at) have += (double)queue[i].bytes; }
  char b[160]; std::snprintf(b, sizeof b, "Downloading %s: %.0f of %.0f MB", queue[at].id.c_str(), have / 1e6, all / 1e6); return b;
}
static void next() {
  if (at >= queue.size()) { done(true, "packs up to date"); return; } const Pack& p = queue[at]; stage = PACK;
  dl = platformDownload(p.url.rfind("http", 0) == 0 ? p.url : indexUrl.substr(0, indexUrl.rfind('/')) + "/" + p.url, dir() + "/" + p.id + ".zip.part");   // (relative to the index)
}
void download(const std::string& url, const std::vector<std::string>& ids) {
  good = false; indexUrl = url; wanted = ids; queue.clear(); at = 0; mkdir(dir().c_str(), 0755); stage = INDEX; said = "Looking for the city's data"; dl = platformDownload(url, dir() + "/index.json.part");
}
static bool safeId(const std::string& s) { return !s.empty() && s[0] != '.' && std::all_of(s.begin(), s.end(), [](char c) { return std::isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.'; }); }   // it becomes a file's name
static bool add(const std::string& id, const geo::Json& all, int depth) {
  for (auto& q : queue) if (q.id == id) return true; if (depth > REQUIRES_DEPTH || !safeId(id)) return false;
  for (auto& p : all.a) if (p["id"].s == id) { for (auto& r : p["requires"].a) if (!add(r.s, all, depth + 1)) return false; queue.push_back({id, p["version"].s, p["url"].s, p["sha256"].s, (int64_t)p["bytes"].num()}); return true; }
  return false;
}
static void gotIndex(const std::string& f) {
  std::string t; if (FILE* h = std::fopen(f.c_str(), "rb")) { char b[4096]; size_t n; while ((n = std::fread(b, 1, sizeof b, h)) > 0) t.append(b, n); std::fclose(h); } std::remove(f.c_str());
  geo::Json j; try { j = geo::Json::parse(t); } catch (...) {} if ((int)j["format"].num() != FORMAT) { done(false, "index: unknown format"); return; } const geo::Json& all = j["packs"];
  for (std::string id : wanted) { if (id.rfind("city:", 0) == 0) { const std::string c = id.substr(5); for (auto& p : all.a) if (p["city"].s == c && p["kind"].s == "basic") id = p["id"].s; } if (!add(id, all, 0)) { done(false, "index has no pack " + id); return; } }
  const auto have = zips(); queue.erase(std::remove_if(queue.begin(), queue.end(), [&](const Pack& p) { return std::any_of(have.begin(), have.end(), [&](const Zip& z) { return z.id == p.id && z.version == p.version; }); }), queue.end()); next();
}
void step() {
  if (stage == IDLE || !dl || !dl->done) return; const auto d = dl;
  if (stage == INDEX) { if (!d->error.empty()) { std::remove(d->file.c_str()); done(false, "index: " + d->error); } else gotIndex(d->file); return; }
  const Pack p = queue[at]; std::string bad = d->error; if (bad.empty() && d->bytes != p.bytes) bad = std::to_string((long long)d->bytes) + " bytes, the index says " + std::to_string((long long)p.bytes); if (bad.empty() && d->sha256 != p.sha256) bad = "sha256 differs from the index";
  const std::string zip = d->file.substr(0, d->file.size() - 5); if (bad.empty() && std::rename(d->file.c_str(), zip.c_str())) bad = "cannot be renamed"; if (!bad.empty()) { std::remove(d->file.c_str()); done(false, p.id + ": " + bad); return; }
  say("PACK downloaded %s %s (%d bytes)", {godot::String(p.id.c_str()), godot::String(p.version.c_str()), (int64_t)p.bytes}); at++; next();
}
#if !defined(__APPLE__) || defined(ENGINE_NULL)
}
std::shared_ptr<Download> platformDownload(const std::string&, const std::string& to) { auto d = std::make_shared<Download>(); d->file = to; d->error = "this build has no pack downloader (the web reads loose files over HTTP)"; d->done = true; return d; }
namespace app::packs {
#endif
}  // namespace app::packs
