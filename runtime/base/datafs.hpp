#pragma once
// Data packs (runtime/ASSETS.md): read game data from mounted zip packs, with the loose repo as the development fallback.
//
// A path is asked for as the game builds it today, `root + "/public/cities/x/v3/1_2.json"`, or as a repo-relative
// path. The mounted packs are searched newest first (advanced over basic over shared), then the loose file on disk.
// Header-only, no Godot types: the plain-clang++ tests and the tile worker threads use it. Reads use pread on a file
// descriptor per pack, never a shared seek position, so any thread may read.
// GP_FILELOG=1 prints each path once, with where it came from: `GP_FILE <rel> <pack id|disk|missing> <bytes>`.
#include <zlib.h>
#undef FAR  // (zconf.h defines FAR empty; geo uses FAR as a name: street_extras.hpp)
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace geo {
namespace datafs {

struct Entry {
  uint16_t method = 0;  // 0 stored, 8 deflated
  uint32_t crc = 0, csize = 0, usize = 0, local = 0;
};

/** One opened zip: its central directory and an open descriptor. No zip64 (ASSETS.md): packs stay under 4 GB. */
class Pack {
 public:
  std::string id, path, manifest;  // id from manifest.json when present, else the file name
  std::unordered_map<std::string, Entry> entries;

  ~Pack() { if (fd >= 0) ::close(fd); }

  /** Open and index `path`. Returns false (with `err`) for a missing, truncated or zip64 file. */
  bool open(const std::string& p, std::string& err) {
    path = p;
    fd = ::open(p.c_str(), O_RDONLY);
    if (fd < 0) { err = "cannot open " + p; return false; }
    const off_t size = ::lseek(fd, 0, SEEK_END);
    if (size < 22) { err = "too small " + p; return false; }
    // end of central directory: the last 22 bytes, or earlier when a comment follows (max 65535)
    const off_t back = size < 22 + 65535 ? size : 22 + 65535;
    std::vector<unsigned char> tail((size_t)back);
    if (!readAt(tail.data(), tail.size(), size - back)) { err = "read failed " + p; return false; }
    long eocd = -1;
    for (long i = (long)tail.size() - 22; i >= 0; i--)
      if (u32(&tail[(size_t)i]) == 0x06054b50) { eocd = i; break; }
    if (eocd < 0) { err = "no end of central directory " + p; return false; }
    const unsigned char* e = &tail[(size_t)eocd];
    const uint32_t count = u16(e + 10), cdSize = u32(e + 12), cdOff = u32(e + 16);
    if (count == 0xFFFF || cdOff == 0xFFFFFFFFu) { err = "zip64 not supported " + p; return false; }
    std::vector<unsigned char> cd(cdSize);
    if (!readAt(cd.data(), cd.size(), cdOff)) { err = "central directory read failed " + p; return false; }
    size_t at = 0;
    for (uint32_t k = 0; k < count; k++) {
      if (at + 46 > cd.size() || u32(&cd[at]) != 0x02014b50) { err = "bad central directory " + p; return false; }
      const unsigned char* h = &cd[at];
      Entry en; en.method = u16(h + 10); en.crc = u32(h + 16); en.csize = u32(h + 20); en.usize = u32(h + 24);
      en.local = u32(h + 42);
      const size_t nl = u16(h + 28), xl = u16(h + 30), cl = u16(h + 32);
      if (at + 46 + nl > cd.size()) { err = "bad name " + p; return false; }
      std::string name((const char*)h + 46, nl);
      if (en.method != 0 && en.method != 8) { err = "unsupported method in " + p + ": " + name; return false; }
      if (!name.empty() && name.back() != '/') entries.emplace(std::move(name), en);
      at += 46 + nl + xl + cl;
    }
    const size_t slash = p.find_last_of('/');
    id = p.substr(slash == std::string::npos ? 0 : slash + 1);
    if (id.size() > 4 && id.compare(id.size() - 4, 4, ".zip") == 0) id.resize(id.size() - 4);
    if (read("manifest.json", manifest)) {  // "id": "..." without a JSON parse (datafs stays dependency-free)
      const size_t q = manifest.find("\"id\"");
      if (q != std::string::npos) {
        const size_t a = manifest.find('"', manifest.find(':', q) + 1), b = manifest.find('"', a + 1);
        if (a != std::string::npos && b != std::string::npos) id = manifest.substr(a + 1, b - a - 1);
      }
    }
    return true;
  }

  bool has(const std::string& name) const { return entries.count(name) != 0; }

  /** The bytes of `name`, inflated and CRC-checked. False when absent or corrupt. */
  bool read(const std::string& name, std::string& out) const {
    auto it = entries.find(name);
    if (it == entries.end()) return false;
    const Entry& en = it->second;
    unsigned char lh[30];
    if (!readAt(lh, 30, en.local) || u32(lh) != 0x04034b50) return false;
    const off_t data = (off_t)en.local + 30 + u16(lh + 26) + u16(lh + 28);
    std::string comp(en.csize, '\0');
    if (en.csize && !readAt(&comp[0], en.csize, data)) return false;
    if (en.method == 0) out = std::move(comp);
    else {
      out.assign(en.usize, '\0');
      z_stream z; std::memset(&z, 0, sizeof z);
      if (inflateInit2(&z, -MAX_WBITS) != Z_OK) return false;
      z.next_in = (Bytef*)comp.data(); z.avail_in = en.csize;
      z.next_out = (Bytef*)&out[0]; z.avail_out = en.usize;
      const int r = inflate(&z, Z_FINISH);
      inflateEnd(&z);
      if (r != Z_STREAM_END || z.total_out != en.usize) return false;
    }
    return (uint32_t)crc32(0, (const Bytef*)out.data(), (uInt)out.size()) == en.crc;
  }

 private:
  int fd = -1;
  static uint16_t u16(const unsigned char* p) { return (uint16_t)(p[0] | p[1] << 8); }
  static uint32_t u32(const unsigned char* p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
  bool readAt(void* buf, size_t n, off_t off) const {
    size_t done = 0;
    while (done < n) {
      const ssize_t r = ::pread(fd, (char*)buf + done, n - done, off + (off_t)done);
      if (r <= 0) return false;
      done += (size_t)r;
    }
    return true;
  }
};

/** GP_DECLARED=<list> (tools/files.py guard CITY QUALITY OUT): what runtime/data/files declares, one key a line. A file that is read, or
 *  found by stat, and is not in it prints `GP_UNDECLARED <key>` once: a hole in the declarations (ASSETS.md). */
inline std::unordered_set<std::string> declaredFiles(const char* list) {
  std::unordered_set<std::string> keys;
  if (!list || !*list) return keys;
  std::ifstream f(list);
  for (std::string line; std::getline(f, line);) if (!line.empty()) keys.insert(line);
  if (keys.empty()) std::fprintf(stderr, "GP_UNDECLARED no list in %s\n", list);
  return keys;
}

/** Files that lie elsewhere under other names (the browser): a line each, "size path", or named "size name path". The text is
 *  kept as it came, with the places of its paths in order: a city has some 10,000, as maps of strings they took four times as much. */
struct Listing {
  std::string text; std::vector<uint32_t> at; bool named = false;
  std::string_view path(uint32_t p) const { const size_t e = text.find('\n', p); return std::string_view(text).substr(p, e == std::string::npos ? e : e - p); }
  void set(std::string t, bool withNames) {
    text = std::move(t); named = withNames; at.clear(); at.shrink_to_fit(); size_t n = 0; for (const char c : text) n += c == '\n'; at.reserve(n + 1);
    for (size_t a = 0; a < text.size();) {
      size_t e = text.find('\n', a); if (e == std::string::npos) e = text.size(); size_t p = text.find(' ', a); if (named && p < e) p = text.find(' ', p + 1);
      if (p < e) at.push_back((uint32_t)p + 1); a = e + 1;
    }
    std::sort(at.begin(), at.end(), [&](uint32_t a, uint32_t b) { return path(a) < path(b); });
  }
  std::vector<uint32_t>::const_iterator from(std::string_view key) const { return std::lower_bound(at.begin(), at.end(), key, [&](uint32_t a, std::string_view k) { return path(a) < k; }); }
  /** the size of `key`, and what to ask for */
  bool find(std::string_view key, uint64_t& size, std::string& name) const {
    const auto i = from(key); if (i == at.end() || path(*i) != key) return false; const size_t nl = *i ? text.rfind('\n', *i - 1) : std::string::npos, line = nl == std::string::npos ? 0 : nl + 1;
    size = std::strtoull(text.c_str() + line, nullptr, 10); if (named) { const size_t a = text.find(' ', line) + 1; name = text.substr(a, *i - 1 - a); } else name = key; return true;
  }
  void folder(const std::string& dir, std::set<std::string>& v) const {
    const std::string d = dir + "/"; for (auto i = from(d); i != at.end(); ++i) { const auto k = path(*i); if (k.compare(0, d.size(), d)) break; if (k.find('/', d.size()) == k.npos) v.emplace(k.substr(d.size())); }
  }
};

/** The mount table and the repo root. One per process. */
struct State {
  std::shared_mutex mu;
  std::vector<std::shared_ptr<Pack>> packs;  // newest first
  std::string root;                          // the loose-file fallback ("" = none)
  bool diskFallback = true;
  // The browser: loose files come over HTTP, by their key ("public/...", "kits/assetkit/...") or by the name a listing gives
  // them. HTTP lists no folders and a size costs a request: the listings answer stat and list. With names, what is in none is not there.
  bool (*fetch)(const std::string& name, std::string& out) = nullptr;
  std::map<std::string, Listing> listings; bool named = false;
  bool listed(const std::string& key, uint64_t& size, std::string& name) const { for (const auto& l : listings) if (l.second.find(key, size, name)) return true; return false; }
  // Data outside the repo (the avatar and asset kits) as pack entries: absolute prefix -> pack key prefix. The defaults
  // match the kit roots the port hard-codes (avatarkit/assets.hpp, veg_port.h, statues_port.cpp); ASSETS.md.
  std::vector<std::pair<std::string, std::string>> aliases = {
    {std::getenv("ASSETKIT_DIR") && *std::getenv("ASSETKIT_DIR") ? std::getenv("ASSETKIT_DIR") : "/Users/dfeldman/assetkit", "kits/assetkit"},
    {"/Users/dfeldman/avatarkit", "kits/avatarkit"},
  };
  std::mutex logMu;
  std::set<std::string> logged, reported;
  bool log = std::getenv("GP_FILELOG") != nullptr;
  std::unordered_set<std::string> declared = declaredFiles(std::getenv("GP_DECLARED"));
};
inline State& state() { static State* s = new State(); return *s; }  // (never destroyed: no teardown-order trouble)

/** The repo root the game's absolute paths start with; also the loose-file fallback. */
inline void setRoot(const std::string& r) {
  State& s = state(); std::unique_lock<std::shared_mutex> l(s.mu);
  s.root = r; while (!s.root.empty() && s.root.back() == '/') s.root.pop_back();
}
inline std::string root() { State& s = state(); std::shared_lock<std::shared_mutex> l(s.mu); return s.root; }
/** Off: only mounted packs are read (the pack-only proof runs, and a shipped app). */
inline void setDiskFallback(bool on) { State& s = state(); std::unique_lock<std::shared_mutex> l(s.mu); s.diskFallback = on; }

/** Mount a pack above those already mounted. Returns the pack id, or "" with `err` set. */
inline std::string mount(const std::string& zipPath, std::string& err) {
  auto p = std::make_shared<Pack>();
  if (!p->open(zipPath, err)) return "";
  State& s = state(); std::unique_lock<std::shared_mutex> l(s.mu);
  s.packs.insert(s.packs.begin(), p);
  return p->id;
}
inline void unmountAll() { State& s = state(); std::unique_lock<std::shared_mutex> l(s.mu); s.packs.clear(); }
inline std::vector<std::string> mounted() {
  State& s = state(); std::shared_lock<std::shared_mutex> l(s.mu);
  std::vector<std::string> v; for (auto& p : s.packs) v.push_back(p->id); return v;
}

/** "a/b/../c" -> "a/c", "a/./b" -> "a/b" (the kits build paths like assetkit/public/../tools/...). */
inline std::string normalize(const std::string& path) {
  if (path.find("/.") == std::string::npos) return path;
  std::vector<std::string> parts; std::string cur;
  for (size_t i = 0; i <= path.size(); i++) {
    if (i == path.size() || path[i] == '/') {
      if (cur == "..") { if (!parts.empty() && parts.back() != "") parts.pop_back(); }
      else if (cur != "." && !(cur.empty() && !parts.empty())) parts.push_back(cur);
      cur.clear();
    } else cur += path[i];
  }
  std::string out;
  for (size_t i = 0; i < parts.size(); i++) out += (i ? "/" : "") + parts[i];
  return out.empty() && !path.empty() && path[0] == '/' ? "/" : out;
}

/** The repo-relative form of a path: strips `root + "/"` and any leading "./" or "/". */
inline std::string relative(const std::string& path0, const std::string& r) {
  std::string p = normalize(path0);
  if (!r.empty() && p.size() > r.size() && p.compare(0, r.size(), r) == 0 && p[r.size()] == '/') p = p.substr(r.size() + 1);
  while (p.compare(0, 2, "./") == 0) p = p.substr(2);
  while (!p.empty() && p[0] == '/') p = p.substr(1);
  return p;
}

inline void undeclared(State& s, const std::string& rel) {
  if (s.declared.empty() || s.declared.count(rel)) return;
  std::lock_guard<std::mutex> l(s.logMu);
  if (s.reported.insert(rel).second) std::fprintf(stderr, "GP_UNDECLARED %s\n", rel.c_str());
}

inline void logOnce(State& s, const std::string& rel, const char* from, size_t n) {
  if (std::strcmp(from, "missing") != 0) undeclared(s, rel);
  if (!s.log) return;
  std::lock_guard<std::mutex> l(s.logMu);
  if (s.logged.insert(rel).second) std::fprintf(stderr, "GP_FILE %s %s %zu\n", rel.c_str(), from, n);
}

/** The pack key of `path` in `rel`; true when it is absolute and neither under the root nor under a kit alias.
 *  For a kit path, `kitDisk` is its loose-file location. */
inline bool outsideKey(const State& s, const std::string& path, std::string& rel, std::string& kitDisk) {
  const std::string n = normalize(path);
  for (const auto& a : s.aliases)
    if (n.size() > a.first.size() && n.compare(0, a.first.size(), a.first) == 0 && n[a.first.size()] == '/') {
      rel = a.second + n.substr(a.first.size()); kitDisk = n; return false;
    }
  const bool outside = !n.empty() && n[0] == '/' && (s.root.empty() || n.compare(0, s.root.size() + 1, s.root + "/") != 0);
  rel = outside ? n : relative(n, s.root);
  return outside;
}

/** Read `path` (absolute under the root, or repo-relative) into `out`: packs first, then the loose file. */
inline bool read(const std::string& path, std::string& out) {
  State& s = state();
  std::shared_lock<std::shared_mutex> l(s.mu);
  std::string rel, kitDisk;
  const bool absOutside = outsideKey(s, path, rel, kitDisk);
  if (!absOutside)
    for (auto& p : s.packs)
      if (p->has(rel)) { const bool ok = p->read(rel, out); logOnce(s, rel, ok ? p->id.c_str() : "corrupt", ok ? out.size() : 0); return ok; }
  if (!s.diskFallback && !absOutside) { logOnce(s, rel, "missing", 0); return false; }
  const std::string disk = absOutside ? path : !kitDisk.empty() ? kitDisk : (s.root.empty() ? rel : s.root + "/" + rel);
  if (s.fetch && !absOutside) { uint64_t n = 0; std::string name = rel; const bool there = s.listed(rel, n, name) || !s.named; if (!there) std::fprintf(stderr, "datafs: not in pack %s\n", rel.c_str());
    const bool ok = there && s.fetch(name, out); logOnce(s, rel, ok ? "http" : "missing", ok ? out.size() : 0); return ok; }
  std::ifstream f(disk, std::ios::binary);
  if (!f) { logOnce(s, rel, "missing", 0); return false; }
  std::stringstream ss; ss << f.rdbuf(); out = ss.str();
  logOnce(s, rel, absOutside ? "outside" : "disk", out.size());
  return true;
}

struct Info { uint64_t size = 0; int64_t mtime = 0; };
/** Size and time of `path` without reading it (time 0 for a pack entry and over HTTP). False when it cannot be read. */
inline bool stat(const std::string& path, Info& out) {
  if (path.empty()) return false;
  State& s = state();
  std::string rel, kitDisk; bool outside;
  { std::shared_lock<std::shared_mutex> l(s.mu);
    outside = outsideKey(s, path, rel, kitDisk);
    // the loose file first: the texture cache's keys carry its time, and a mounted pack must not change them
    if (s.diskFallback || outside) {
      if (s.fetch && !outside) { std::string name; if (s.listed(rel, out.size, name)) { undeclared(s, rel); out.mtime = 0; return true; } }
      else { struct ::stat sb; if (::stat((outside ? path : !kitDisk.empty() ? kitDisk : (s.root.empty() ? rel : s.root + "/" + rel)).c_str(), &sb) == 0) { if (!S_ISDIR(sb.st_mode)) undeclared(s, rel); out.size = (uint64_t)sb.st_size; out.mtime = (int64_t)sb.st_mtime; return true; } }
    }
    if (outside) return false;
    for (auto& p : s.packs) { auto it = p->entries.find(rel); if (it != p->entries.end()) { undeclared(s, rel); out.size = it->second.usize; out.mtime = 0; return true; } }
    if (!s.fetch || !s.diskFallback) return false; }
  std::string b; if (!read(path, b)) return false;   // newer than the index
  out.size = b.size(); out.mtime = 0; return true;
}

/** True when `path` can be read (a pack entry or a loose file). */
inline bool exists(const std::string& path) { Info i; return stat(path, i); }

/** The file names in a folder: loose files and pack entries. */
inline std::vector<std::string> list(const std::string& dir) {
  State& s = state(); std::shared_lock<std::shared_mutex> l(s.mu);
  std::string rel, kitDisk; const bool outside = outsideKey(s, dir, rel, kitDisk); std::set<std::string> v;
  if (s.fetch && !outside) for (const auto& l : s.listings) l.second.folder(rel, v);
  else if (s.diskFallback || outside) {
    if (DIR* d = ::opendir((outside ? dir : !kitDisk.empty() ? kitDisk : (s.root.empty() ? rel : s.root + "/" + rel)).c_str())) {
      while (dirent* e = ::readdir(d)) if (e->d_name[0] != '.') v.insert(e->d_name);
      ::closedir(d);
    }
  }
  if (!outside) for (auto& p : s.packs) for (auto& e : p->entries) if (e.first.size() > rel.size() + 1 && e.first[rel.size()] == '/' && e.first.compare(0, rel.size(), rel) == 0 && e.first.find('/', rel.size() + 1) == std::string::npos) v.insert(e.first.substr(rel.size() + 1));
  return {v.begin(), v.end()};
}

/** Read loose files with `f`. `named`: only what the listings name, by the name they give; else also what they lack, by its key. */
inline void setFetch(bool (*f)(const std::string&, std::string&), bool named) { State& s = state(); std::unique_lock<std::shared_mutex> l(s.mu); s.fetch = f; s.named = named; }
/** The listing `which` ("" of text: none) in place of the one it was. Not from inside a read. */
inline void setListing(const std::string& which, std::string text) {
  State& s = state(); Listing n; n.set(std::move(text), s.named); std::unique_lock<std::shared_mutex> l(s.mu); if (n.at.empty()) s.listings.erase(which); else s.listings[which] = std::move(n);
}
/** The key of a path as the game writes it. */
inline std::string keyOf(const std::string& path) { State& s = state(); std::shared_lock<std::shared_mutex> l(s.mu); std::string rel, disk; outsideKey(s, path, rel, disk); return rel; }

/** Pack sweep (main.gd --pack-sweep, ASSETS.md Inventory): while on, the ride streams round this tile instead of the
 *  rider's, so every tile of a city goes through the ride's own tile build (and adoption) while GP_FILELOG records what
 *  it reads. The one hook is ride_port.cpp's streaming focus (`focusOr`). Main thread only. */
struct SweepFocus { std::atomic<bool> on{false}; std::atomic<int> tx{0}, tz{0}; };
inline SweepFocus& sweepFocus() { static SweepFocus s; return s; }
inline std::pair<int, int> focusOr(std::pair<int, int> rider) {
  const SweepFocus& s = sweepFocus();
  return s.on ? std::make_pair(s.tx.load(), s.tz.load()) : rider;
}

}  // namespace datafs
}  // namespace geo
