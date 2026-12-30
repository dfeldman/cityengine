// greens.hpp — the scanned pots and plants (Poly Haven, CC0; packed by tools/greens-bake.py into assets/greens): read once, drawn as furniture marks of the kinds GREEN + Green (godot/src/furniture_port.cpp).
#pragma once
#include <array>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>
#include "city_data.hpp"
#include "furniture_marks.hpp"
#include "json.hpp"
namespace geo { namespace greens {
/** in the order of tools/greens-bake.py ITEMS. POT and BOX kinds are empty, the _POT kinds hold their plant already, the rest grows out of the ground at its zero */
enum Green : int { PALM_POT = 0, BUSH_POT, SUCCULENT_POT, CLAY, BOX_A, BOX_B, BOX_C, SHRUB_A, SHRUB_B, SHRUB_C, SHRUB_D, ANTHURIUM, CALATHEA, PERIWINKLE, PERIWINKLE_B, FERN, FERN_B, EMPODIUM, EMPODIUM_B, GAZANIA, WEED, WEED_B, NETTLE, DANDELION, SORREL, COUNT };
struct Level { uint32_t base = 0, nv = 0, first = 0, ni = 0; };
struct Item { std::string name; std::array<float, 6> box{}; Level level[3]; };
struct Vert { float x, y, z; int8_t n[4]; uint16_t u, v; uint32_t layer; };
struct Lib { bool ok = false; int size = 0, layers = 0; std::vector<bool> cut; std::vector<Item> items; std::vector<Vert> v; std::vector<uint16_t> i; };
inline std::string& root() { static std::string r; return r; }   // set before the first tile is built: the folder that holds runtime/
inline const Lib& lib() {
  static Lib L; static std::once_flag f; std::call_once(f, [] { try {
    const std::string d = root() + "/runtime/assets/greens/", b = cityReadFile(d + "greens.bin"); const Json j = Json::parse(cityReadFile(d + "greens.json")); const size_t nv = (size_t)j["vertices"].n; if (nv * sizeof(Vert) > b.size()) return;
    L.size = (int)j["size"].n; L.layers = (int)j["layers"].n; for (const Json& c : j["cut"].a) L.cut.push_back(c.b); L.v.resize(nv); std::memcpy(L.v.data(), b.data(), nv * sizeof(Vert)); L.i.resize((b.size() - nv * sizeof(Vert)) / 2); std::memcpy(L.i.data(), b.data() + nv * sizeof(Vert), L.i.size() * 2);
    for (const Json& q : j["items"].a) { Item it; it.name = q["name"].s; for (size_t k = 0; k < 6; k++) it.box[k] = (float)q["box"].a[k].n; for (size_t k = 0; k < 3; k++) { const auto& l = q["levels"].a[k].a; it.level[k] = {(uint32_t)l[0].n, (uint32_t)l[1].n, (uint32_t)l[2].n, (uint32_t)l[3].n}; } L.items.push_back(it); } L.ok = (int)L.items.size() == COUNT;
  } catch (const std::exception&) {} }); return L;
}
/** one of them at x, y, z; `tall` its height as a share of the scan's, `wide` its breadth. True: it will be drawn */
inline bool put(const MeshBuilder& out, int g, double x, double y, double z, double yaw, double tall = 1, double wide = 1, fine::Tint tone = {1, 1, 1}) { return lib().ok && fine::mark(out, fine::GREEN + g, x, y, z, yaw, tone, {1, 1, 1}, tall, wide); }
} }
