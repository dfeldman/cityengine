// avatarkit/assets.hpp — avatarkit/src/body/mhassets.ts (index, proxies), proxybin.ts (decodeProxy), mhmodifiers.ts (modifier defs, macroFactors,
// targetWeights, applyTargets), and the base mesh (body/mhbase.json, read by mhbody.ts). The assets stay local for now: AK_ASSETS (public/mh/) and
// AK_MHBASE are read from disk (override with setAssetRoot / setMhBase; the TS reads them over fetch or node fs the same way).
// Loading is lazy (the TS preloads, then builds synchronously): a proxy or target is read on first use and cached.
#pragma once
#include "../datafs.hpp"
#include "../mem_cap.hpp"
#include <mutex>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../json.hpp"
#include "spec.hpp"

namespace geo {
namespace avatarkit {

inline std::string& assetRootRef() { static std::string r = "/Users/dfeldman/avatarkit/public/mh/"; return r; }
inline std::string& mhBaseRef() { static std::string r = "/Users/dfeldman/avatarkit/src/body/mhbase.json"; return r; }
inline void setAssetRoot(const std::string& r) { assetRootRef() = r.empty() || r.back() == '/' ? r : r + "/"; }  // mhassets.ts:62 setAssetBase
inline void setMhBase(const std::string& p) { mhBaseRef() = p; }

inline std::string akReadFile(const std::string& path) {
  std::string s;
  if (!geo::datafs::read(path, s)) throw std::runtime_error("avatarkit: cannot read " + path);  // (pack or loose file)
  return s;
}

// mhmodifiers.ts:29  ModifierDef / ModifierDefs (public/mh/modifiers.json)
struct ModifierDef { std::string name; double min = -1, max = 1; std::optional<std::string> neg; std::string pos; };
struct MacroTarget { std::string target; std::vector<std::string> parts; };
struct ModifierDefs { std::vector<MacroTarget> macroTargets; std::vector<ModifierDef> modifiers; };
inline const ModifierDefs& modifierDefs() {  // mhmodifiers.ts:41 loadModifierDefs / :46 modifierDefs
  static const ModifierDefs d = [] {
    Json j = Json::parse(akReadFile(assetRootRef() + "modifiers.json"));
    ModifierDefs out;
    for (auto& t : j["macroTargets"].a) {
      MacroTarget m;
      m.target = t["target"].str();
      for (auto& p : t["parts"].a) m.parts.push_back(p.str());
      out.macroTargets.push_back(std::move(m));
    }
    for (auto& t : j["modifiers"].a) {
      ModifierDef m;
      m.name = t["name"].str();
      m.min = t["min"].n;
      m.max = t["max"].n;
      const Json& tg = t["targets"];
      if (tg[0].type == Json::Str) m.neg = tg[0].str();
      m.pos = tg[1].str();
      out.modifiers.push_back(std::move(m));
    }
    return out;
  }();
  return d;
}

// mhmodifiers.ts:51  macroFactors (human.py _set*Vals)
using Factors = std::map<std::string, double>;
inline Factors macroFactors(const Macros& m) {
  auto c = [](double x) { return jsMin(1, jsMax(0, x)); };
  Factors f;
  auto tri = [&](double x, const char* lo, const char* mid, const char* hi) {
    double up = jsMax(0, c(x) * 2 - 1), down = jsMax(0, 1 - c(x) * 2);
    f[lo] = down;
    f[mid] = 1 - up - down;
    f[hi] = up;
  };
  double a = c(m[Age]);
  if (a < 0.5) {
    double young = jsMax(0, (a - 0.1875) * 3.2);
    f["baby"] = jsMax(0, 1 - a * 5.333);
    f["young"] = young;
    f["child"] = jsMax(0, jsMin(1, 5.333 * a) - young);
    f["old"] = 0;
  } else {
    double old = jsMax(0, a * 2 - 1);
    f["baby"] = 0;
    f["child"] = 0;
    f["young"] = 1 - old;
    f["old"] = old;
  }
  double eth = c(m[African]) + c(m[Asian]) + c(m[Caucasian]);
  auto e = [&](double x) { return eth > 1e-6 ? c(x) / eth : 1.0 / 3; };
  f["female"] = 1 - c(m[Gender]);
  f["male"] = c(m[Gender]);
  tri(m[Muscle], "minmuscle", "averagemuscle", "maxmuscle");
  tri(m[Weight], "minweight", "averageweight", "maxweight");
  f["minheight"] = jsMax(0, 1 - c(m[Height]) * 2);
  f["maxheight"] = jsMax(0, c(m[Height]) * 2 - 1);
  f["uncommonproportions"] = jsMax(0, 1 - c(m[BodyProportions]) * 2);
  f["idealproportions"] = jsMax(0, c(m[BodyProportions]) * 2 - 1);
  tri(m[BreastSize], "mincup", "averagecup", "maxcup");
  tri(m[BreastFirmness], "minfirmness", "averagefirmness", "maxfirmness");
  f["african"] = e(m[African]);
  f["asian"] = e(m[Asian]);
  f["caucasian"] = e(m[Caucasian]);
  return f;
}

// insertion-ordered Map<string, number>
struct OrderedWeights {
  std::vector<std::pair<std::string, double>> items;
  std::unordered_map<std::string, size_t> at;
  void add(const std::string& k, double w) {  // out.set(k, (out.get(k) ?? 0) + w)
    auto it = at.find(k);
    if (it == at.end()) { at[k] = items.size(); items.emplace_back(k, w); }
    else items[it->second].second += w;
  }
};
// mhmodifiers.ts:96  targetWeights: every target with a non-zero weight for these values
inline OrderedWeights targetWeights(const Macros& macros, const std::vector<std::pair<std::string, double>>& mods) {
  const ModifierDefs& d = modifierDefs();
  OrderedWeights out;
  Factors f = macroFactors(macros);
  for (auto& mt : d.macroTargets) {
    double w = 1;
    for (auto& p : mt.parts) { auto it = f.find(p); w *= (it == f.end() ? 0.0 : it->second); }
    if (w > 1e-5) out.add(mt.target, w);
  }
  std::unordered_map<std::string, const ModifierDef*> byName;
  for (auto& m : d.modifiers) byName[m.name] = &m;  // (new Map(...): a later duplicate wins)
  for (auto& kv : mods) {
    auto it = byName.find(kv.first);
    if (it == byName.end() || !std::isfinite(kv.second)) continue;
    const ModifierDef& m = *it->second;
    double v = jsMin(m.max, jsMax(m.min, kv.second));
    if (v > 1e-5) out.add(m.pos, v);
    else if (v < -1e-5 && m.neg) out.add(*m.neg, -v);
  }
  return out;
}

// mhmodifiers.ts:119  packed targets: <root>/targets/<t>.bin = uint32 n, float32 step, uint16 idx[n] (padded to 4), int16 d[3n]
/** what was read last, up to `most` bytes on a phone (geo/mem_cap.hpp), everything elsewhere; whoever holds a pointer keeps his piece */
template <class T> struct AssetCache {
  struct Row { std::shared_ptr<const T> p; size_t bytes = 0; uint64_t at = 0; };
  std::unordered_map<std::string, Row> rows; std::mutex mu; size_t held = 0; uint64_t clock = 0;
  std::shared_ptr<const T> find(const std::string& k) { auto it = rows.find(k); if (it == rows.end()) return nullptr; it->second.at = ++clock; return it->second.p; }
  std::shared_ptr<const T> put(const std::string& k, std::shared_ptr<const T> p, size_t bytes, size_t most) {
    rows[k] = {p, bytes, ++clock}; held += bytes;
    while (geo::memcap::phone && held > most && rows.size() > 1) { auto old = rows.begin(); for (auto i = rows.begin(); i != rows.end(); ++i) if (i->second.at < old->second.at) old = i; held -= old->second.bytes; rows.erase(old); }
    return p;
  }
};
constexpr size_t TARGETS_MOST = 6u << 20, PROXIES_MOST = 8u << 20;
struct PackedTarget { std::vector<uint16_t> idx; std::vector<int16_t> d; float step = 0; };
inline std::shared_ptr<const PackedTarget> loadTarget(const std::string& t) {
  static AssetCache<PackedTarget> cache;  // (port: the crowd, entertainer and main-thread bakes fill this cache at once; an unlocked rehash was a worker segfault)
  std::lock_guard<std::mutex> lk(cache.mu);
  if (auto had = cache.find(t)) return had;
  std::string buf = akReadFile(assetRootRef() + "targets/" + t + ".bin");
  auto px = std::make_shared<PackedTarget>();
  uint32_t n;
  std::memcpy(&n, buf.data(), 4);
  std::memcpy(&px->step, buf.data() + 4, 4);
  size_t pad = (size_t)((n * 2 + 3) & ~3u);
  px->idx.resize(n);
  px->d.resize((size_t)n * 3);
  std::memcpy(px->idx.data(), buf.data() + 8, n * 2);
  std::memcpy(px->d.data(), buf.data() + 8 + pad, (size_t)n * 3 * 2);
  return cache.put(t, px, (size_t)n * 8, TARGETS_MOST);
}
// mhmodifiers.ts:154  applyTargets: adds the targets' moves to the base mesh positions P (metres, every vertex)
inline void applyTargets(std::vector<double>& P, const Macros& macros, const std::vector<std::pair<std::string, double>>& mods) {
  OrderedWeights tw = targetWeights(macros, mods);
  for (auto& kv : tw.items) {
    const auto held = loadTarget(kv.first); const PackedTarget& px = *held;
    double s = kv.second * (double)px.step;
    for (size_t k = 0; k < px.idx.size(); k++) {
      size_t v = 3 * (size_t)px.idx[k];
      P[v] += s * px.d[3 * k];
      P[v + 1] += s * px.d[3 * k + 1];
      P[v + 2] += s * px.d[3 * k + 2];
    }
  }
}

// mhproxy.ts:11  MhProxy (a MakeHuman proxy: hair, eyebrows, eyelashes, clothes, body)
struct FitRow { double v[9]; };  // a, b, c (base vertices), wa, wb, wc, dx, dy, dz
struct ScaleSpec { double v[3][3]; };  // x, y, z each [a, b, d]
struct MhProxy {
  std::string kind, id;
  std::vector<FitRow> fit;
  ScaleSpec scale{};
  std::vector<double> uv;
  std::vector<uint32_t> tris;
  std::vector<uint32_t> lodMedium, lodLow;
  bool hasMedium = false, hasLow = false;
  std::vector<uint32_t> deleteVerts;
  std::string slot;
  bool hasSlot = false;
  double zDepth = 0;
  Json material;
};

// proxybin.ts:73  decodeProxy
inline MhProxy decodeProxy(const std::string& buf) {
  auto u32 = [&](size_t o) { uint32_t x; std::memcpy(&x, buf.data() + o, 4); return x; };
  if (u32(0) != 0x5850484d) throw std::runtime_error("not a MakeHuman proxy (.bin)");
  if (u32(4) != 1) throw std::runtime_error("proxy format version");
  uint32_t len = u32(8);
  Json meta = Json::parse(buf.substr(12, len));
  size_t o = (12 + (size_t)((len + 3) / 4) * 4) / 2;
  const uint16_t* u16 = reinterpret_cast<const uint16_t*>(buf.data());
  const int16_t* i16 = reinterpret_cast<const int16_t*>(buf.data());
  size_t n = (size_t)meta["n"].n;
  double wStep = meta["wStep"].n, oStep = meta["oStep"].n;
  MhProxy p;
  p.kind = meta["kind"].str();
  p.id = meta["id"].str();
  if (meta.has("slot")) { p.slot = meta["slot"].str(); p.hasSlot = true; }
  for (int k = 0; k < 3; k++) { const char* nm[3] = {"x", "y", "z"}; for (int c = 0; c < 3; c++) p.scale.v[k][c] = meta["scale"][nm[k]][c].n; }
  p.zDepth = meta["zDepth"].n;
  p.material = meta["material"];
  p.fit.resize(n);
  for (size_t i = 0; i < n; i++) for (int k = 0; k < 3; k++) p.fit[i].v[k] = u16[o + 3 * i + k];
  o += 3 * n;
  for (size_t i = 0; i < n; i++) for (int k = 0; k < 3; k++) p.fit[i].v[3 + k] = i16[o + 3 * i + k] * wStep;
  o += 3 * n;
  for (size_t i = 0; i < n; i++) for (int k = 0; k < 3; k++) p.fit[i].v[6 + k] = i16[o + 3 * i + k] * oStep;
  o += 3 * n;
  p.uv.resize(2 * n);
  for (size_t i = 0; i < n; i++) for (int k = 0; k < 2; k++) p.uv[2 * i + k] = meta["uvMin"][k].n + u16[o + 2 * i + k] * meta["uvStep"][k].n;
  o += 2 * n;
  size_t t = (size_t)meta["t"].n;
  p.tris.assign(u16 + o, u16 + o + 3 * t);
  o += 3 * t;
  for (const char* q : {"medium", "low"}) {
    const Json* lt = meta["lods"].find(q);
    size_t tt = lt ? (size_t)lt->n : 0;
    if (!tt) continue;
    auto& dst = std::string(q) == "medium" ? p.lodMedium : p.lodLow;
    dst.assign(u16 + o, u16 + o + 3 * tt);
    (std::string(q) == "medium" ? p.hasMedium : p.hasLow) = true;
    o += 3 * tt;
  }
  p.deleteVerts.assign(u16 + o, u16 + o + (size_t)meta["d"].n);
  return p;
}

// mhassets.ts:140  loadProxy / loadedProxy
inline std::shared_ptr<const MhProxy> loadProxy(const std::string& kind, const std::string& id) {
  static AssetCache<MhProxy> cache;  // (port: filled from several bake threads at once, as loadTarget)
  std::lock_guard<std::mutex> lk(cache.mu);
  std::string key = kind + "/" + id;
  if (auto had = cache.find(key)) return had;
  auto p = std::make_shared<MhProxy>(decodeProxy(akReadFile(assetRootRef() + "proxy/" + kind + "/" + id + ".bin")));
  const size_t bytes = p->fit.size() * sizeof(FitRow) + p->uv.size() * 8 + (p->tris.size() + p->lodMedium.size() + p->lodLow.size() + p->deleteVerts.size()) * 4;
  return cache.put(key, p, bytes, PROXIES_MOST);
}

// mhassets.ts:114  garmentSlot(id): the designer slot from index.json (every asset, the withdrawn too)
inline const std::string* garmentSlot(const std::string& id) {
  static const std::unordered_map<std::string, std::string> slots = [] {
    std::unordered_map<std::string, std::string> m;
    Json j = Json::parse(akReadFile(assetRootRef() + "index.json"));
    for (auto& a : j["assets"].a)
      if (a["kind"].str() == "clothes" && a.has("slot") && !m.count(a["id"].str())) m[a["id"].str()] = a["slot"].str();
    return m;
  }();
  auto it = slots.find(id);
  return it == slots.end() ? nullptr : &it->second;
}

// mhbody.ts:23  MhAsset: body/mhbase.json (MakeHuman hm08 base mesh, skeleton, skin weights, eyes)
struct MhBase {
  std::vector<std::string> bones;
  std::vector<double> positions;
  std::vector<uint32_t> tris, used;
  std::vector<uint32_t> renderSrc, renderTris;
  std::vector<double> renderUv;
  std::vector<double> ao;
  std::vector<std::vector<double>> weights;
  std::map<std::string, std::vector<uint32_t>> joints;
  std::vector<std::string> fingerBones;
  std::map<std::string, std::vector<uint32_t>> fingerJoints;
  std::vector<std::pair<uint32_t, std::vector<double>>> fingerWeights;  // ascending vertex order (JS orders integer keys ascending)
  std::vector<uint8_t> isFingerVertex;
  MhProxy eyes;
  std::vector<uint32_t> eyesCornea;
  std::vector<double> eyesUv;
};
inline const MhBase& mhBase() {
  static const MhBase A = [] {
    Json j = Json::parse(akReadFile(mhBaseRef()));
    MhBase a;
    for (auto& b : j["bones"].a) a.bones.push_back(b.str());
    auto dv = [](const Json& x) { std::vector<double> v; v.reserve(x.a.size()); for (auto& e : x.a) v.push_back(e.n); return v; };
    auto uv = [](const Json& x) { std::vector<uint32_t> v; v.reserve(x.a.size()); for (auto& e : x.a) v.push_back((uint32_t)e.n); return v; };
    a.positions = dv(j["positions"]);
    a.tris = uv(j["tris"]);
    a.used = uv(j["used"]);
    a.renderSrc = uv(j["render"]["src"]);
    a.renderTris = uv(j["render"]["tris"]);
    a.renderUv = dv(j["render"]["uv"]);
    if (j.has("ao")) a.ao = dv(j["ao"]);
    for (auto& w : j["weights"].a) a.weights.push_back(dv(w));
    for (auto& kv : j["joints"].o) a.joints[kv.first] = uv(kv.second);
    const Json& F = j["fingers"];
    for (auto& b : F["bones"].a) a.fingerBones.push_back(b.str());
    for (auto& kv : F["joints"].o) a.fingerJoints[kv.first] = uv(kv.second);
    for (auto& kv : F["weights"].o) a.fingerWeights.emplace_back((uint32_t)std::strtoul(kv.first.c_str(), nullptr, 10), dv(kv.second));
    std::sort(a.fingerWeights.begin(), a.fingerWeights.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    a.isFingerVertex.assign(a.positions.size() / 3, 0);
    for (auto& fw : a.fingerWeights) a.isFingerVertex[fw.first] = 1;
    const Json& E = j["eyes"];
    for (auto& r : E["fit"].a) { FitRow fr; for (int k = 0; k < 9; k++) fr.v[k] = r[k].n; a.eyes.fit.push_back(fr); }
    const char* nm[3] = {"x", "y", "z"};
    for (int k = 0; k < 3; k++) for (int c = 0; c < 3; c++) a.eyes.scale.v[k][c] = E["scale"][nm[k]][c].n;
    a.eyes.tris = uv(E["tris"]);
    a.eyesCornea = uv(E["cornea"]);
    a.eyesUv = dv(E["uv"]);
    return a;
  }();
  return A;
}

}  // namespace avatarkit
}  // namespace geo
