#pragma once
// base/tune.hpp — numbers and feature flags kept in text files, so that they can be changed without compiling.
//
//   TUNE(double, LAMP_REACH, 27);          // in lamp_port.h, in place of   constexpr double LAMP_REACH = 27;
//   runtime/tune/*.conf:   lamp_port.LAMP_REACH = 27      # the file the number lives in, a dot, its name.  Or once:  [lamp_port]
//
// The value in the code is the one used where the files say nothing. The files are read when the game starts and, in a development build, again whenever one is saved:
// a number read each frame changes at once; one that a tile was built from needs the ride started again (tune::onChange). TUNE_<section>_<NAME>=v in the environment wins over both.
// runtime/tools/tune.py: lists every number there is, writes the files, checks them. Shaders: `shader.<include file>.<CONST> = v` is put in by engine/tools/bake_shaders.py.
// Not for array sizes or anything the compiler must know. T is double, float, int or bool; flags take 0/1, true/false, on/off.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <type_traits>
#include <vector>
namespace tune {
struct Item { char kind; void* at; double def; };
struct State { std::map<std::string, std::vector<Item>> items; std::map<std::string, double> set; std::string dir; std::map<std::string, std::filesystem::file_time_type> times; std::vector<std::function<void(const std::set<std::string>&)>> hooks; };
inline State& state() { static State* s = new State(); return *s; }
inline void put(const Item& i, double v) { if (i.kind == 'd') *(double*)i.at = v; else if (i.kind == 'f') *(float*)i.at = (float)v; else if (i.kind == 'i') *(int*)i.at = (int)v; else *(bool*)i.at = v != 0; }
inline std::string stem(const char* file) { std::string f = file; f = f.substr(f.find_last_of('/') + 1); return f.substr(0, f.find('.')); }
template <class T> const T& ref(const char* file, const char* name, T def) {
  static_assert(std::is_same_v<T, double> || std::is_same_v<T, float> || std::is_same_v<T, int> || std::is_same_v<T, bool>); T* at = new T(def); State& s = state(); const std::string sec = stem(file), key = sec + "." + name;
  const Item it{std::is_same_v<T, double> ? 'd' : std::is_same_v<T, float> ? 'f' : std::is_same_v<T, int> ? 'i' : 'b', at, (double)def}; s.items[key].push_back(it);   // (a header's number is one object; two files of the same name share a key)
  if (auto q = s.set.find(key); q != s.set.end()) put(it, q->second); return *at;
}
inline bool number(const std::string& t, double& v) { if (t == "true" || t == "on" || t == "yes") return v = 1, true; if (t == "false" || t == "off" || t == "no") return v = 0, true; char* e = nullptr; v = std::strtod(t.c_str(), &e); return e != t.c_str() && !*e; }
inline std::string trim(std::string t) { const size_t a = t.find_first_not_of(" \t\r"), b = t.find_last_not_of(" \t\r"); return a == std::string::npos ? "" : t.substr(a, b - a + 1); }
/** one file's text into `out`; complaints name the line */
inline void parse(const std::string& text, const std::string& name, std::map<std::string, double>& out) {
  std::string sec; size_t at = 0; int n = 0;
  while (at < text.size()) {
    size_t e = text.find('\n', at); if (e == std::string::npos) e = text.size(); std::string l = text.substr(at, e - at); at = e + 1; n++; l = trim(l.substr(0, l.find('#'))); if (l.empty()) continue;
    if (l.front() == '[' && l.back() == ']') { sec = trim(l.substr(1, l.size() - 2)); if (!sec.empty()) sec += "."; continue; }
    const size_t q = l.find('='); double v; if (q == std::string::npos || !number(trim(l.substr(q + 1)), v)) { std::fprintf(stderr, "tune: %s:%d cannot be read: %s\n", name.c_str(), n, l.c_str()); continue; }
    out[sec + trim(l.substr(0, q))] = v;
  }
}
/** the values as the files have them now, into every number; the keys that changed are returned */
inline std::set<std::string> apply(std::map<std::string, double> now) {
  State& s = state(); std::set<std::string> ch;
  for (auto& [k, v] : s.items) { std::string e = "TUNE_" + k; for (char& c : e) if (c == '.') c = '_'; double x; if (const char* t = std::getenv(e.c_str()); t && number(t, x)) now[k] = x; }
  for (auto& [k, its] : s.items) { const auto a = s.set.find(k), b = now.find(k); const double was = a == s.set.end() ? its[0].def : a->second, is = b == now.end() ? its[0].def : b->second; if (was != is) ch.insert(k); for (auto& i : its) put(i, b == now.end() ? i.def : is); }
  for (auto& [k, v] : now) if (k.rfind("shader.", 0) == 0) { const auto a = s.set.find(k); if (a == s.set.end() || a->second != v) ch.insert(k); } else if (k.rfind("quality.", 0) == 0) { const auto a = s.set.find(k); if (a == s.set.end() || a->second != v) ch.insert(k); } else if (!s.items.count(k)) std::fprintf(stderr, "tune: nothing reads %s\n", k.c_str());
  for (auto& [k, v] : s.set) if (k.rfind("shader.", 0) == 0 && !now.count(k)) ch.insert(k);
  s.set = std::move(now); return ch;
}
/** read(path) gives a packed file's text where there is no folder (a phone, the web) */
inline std::set<std::string> load(const std::string& dir, const std::function<bool(const std::string&, std::string&)>& read) {
  State& s = state(); s.dir = dir; s.times.clear(); std::map<std::string, double> now; std::string list, t; std::vector<std::string> names; std::error_code ec;
  for (auto& f : std::filesystem::directory_iterator(dir, ec)) if (f.path().extension() == ".conf") { names.push_back(f.path().filename().string()); s.times[f.path().string()] = std::filesystem::last_write_time(f.path(), ec); }
  if (names.empty()) names = {"city.conf", "light.conf", "life.conf", "ride.conf", "flags.conf", "shaders.conf"}; std::sort(names.begin(), names.end());
  for (auto& n : names) if (read(dir + "/" + n, t)) parse(t, n, now); return apply(std::move(now));
}
/** development: were the files saved since? Then read them again and tell whoever asked. Main thread, about twice a second */
inline void poll(const std::function<bool(const std::string&, std::string&)>& read) {
  State& s = state(); if (s.times.empty()) return; std::error_code ec; bool ch = false; for (auto& [f, t] : s.times) { const auto n = std::filesystem::last_write_time(f, ec); ch |= !ec && n != t; } if (!ch) return;
  const auto c = load(s.dir, read); for (auto& k : c) std::printf("tune: %s = %g\n", k.c_str(), s.set.count(k) ? s.set[k] : s.items.count(k) ? s.items[k][0].def : 0.0); std::fflush(stdout); if (!c.empty()) for (auto& h : s.hooks) h(c);
}
/** a field of a table: TUNE_AT(ATTIC, maxWalls) right after the table, in the same file */
template <class T> int bind(const char* file, const char* name, T& at) { State& s = state(); const std::string key = stem(file) + "." + name; const Item it{std::is_same_v<T, double> ? 'd' : std::is_same_v<T, float> ? 'f' : std::is_same_v<T, int> ? 'i' : 'b', &at, (double)at}; s.items[key].push_back(it); if (auto q = s.set.find(key); q != s.set.end()) put(it, q->second); return 0; }
/** is a section's number built into the tiles (then a change starts the ride again)? Everything is, but what lives in these */
inline bool builds(const std::string& sec) { static const char* live[] = {"cars_port", "trams_port", "traffic", "rider_favour", "free_", "strollers", "crowd", "cast", "birds", "critters", "dogs", "aircraft", "boats_port", "river_traffic", "zoo", "rider"}; for (auto* l : live) if (sec.rfind(l, 0) == 0) return false; return true; }
inline void onChange(std::function<void(const std::set<std::string>&)> f) { state().hooks.push_back(std::move(f)); }
}  // namespace tune
#define TUNE(T, NAME, DEF) inline const T& NAME = ::tune::ref<T>(__FILE__, #NAME, (T)(DEF))
#define TUNE_CAT2(a, b) a##b
#define TUNE_CAT(a, b) TUNE_CAT2(a, b)
// (static: the count differs from object to object, so an inline tune_7 would be another field in each and the linker would keep one)
#define TUNE_AT(OBJ, FIELD) [[maybe_unused]] static const int TUNE_CAT(tune_, __COUNTER__) = ::tune::bind(__FILE__, #OBJ "." #FIELD, OBJ.FIELD)
