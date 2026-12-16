// flags_port.cpp — see flags_port.h. Counterpart: render/flags.ts flagsLayer.build + flagPoles (geo/flags.hpp).
#include "datafs.hpp"
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "flags_port.h"
#include "quality.h"
#include "../../geo/flags.hpp"

#include <cstdlib>
#include <fstream>

namespace gp {
using namespace godot;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
}

struct FlagsBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = true, debug = false;
  int segs = 8; double wind = 1;
  std::vector<geo::flags::Placed> placed;
  std::atomic<long> nTiles{0}, nPoles{0}, nFlags{0}, nStreamers{0}, nTris{0};
};

FlagsBuilder::FlagsBuilder() {}
FlagsBuilder::~FlagsBuilder() {}
long FlagsBuilder::poles() const { return I ? I->nPoles.load() : 0; }
long FlagsBuilder::flags() const { return I ? I->nFlags.load() : 0; }
long FlagsBuilder::streamers() const { return I ? I->nStreamers.load() : 0; }
long FlagsBuilder::poleCount() const { return I ? (long)I->placed.size() : 0; }

void FlagsBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG");
  const gq::Cfg& q = gq::cfg();
  m.on = q.flags && !envOn("GP_NOFLAGS") && !envOn("GP_NOEXTRAS");  // game.ts:1063 !off.has('flags')
  m.segs = std::max(1, q.flagSegs); m.wind = q.flagWind;
  if (!m.on) return;
  // flags.ts:703 flagPoles: OSM's (tools/flags.ts) then the hand-placed ones (`<city>-placed.json`); a missing file is none
  std::vector<geo::flags::FlagPole> poles;
  for (const std::string& n : {cd.city, cd.city + "-placed"}) {
    const std::string f = cd.root + "/public/flags/" + n + ".json";
    if (!geo::datafs::exists(f)) continue;
    try {
      const std::string text = geo::cityReadFile(f);
      const size_t k = text.find_first_not_of(" \t\r\n");
      if (k == std::string::npos || text[k] != '[') continue;
      for (auto& p : geo::flags::parsePoles(geo::Json::parse(text))) poles.push_back(std::move(p));
    } catch (const std::exception& e) { UtilityFunctions::printerr(String("flags: ") + f.c_str() + ": " + e.what()); }
  }
  const geo::Projection pr({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n});  // game.ts:1064 new Projection(pkg.origin)
  m.placed = geo::flags::place(poles, pr);
  if (m.placed.empty()) m.on = false;
}

void FlagsBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I;
  geo::Terrain& terrain = *m.city->terrain;
  const geo::flags::Rect4 rect{tx * m.TILE, tz * m.TILE, (tx + 1) * m.TILE, (tz + 1) * m.TILE};
  // (the cloth's streamers are 12 segments against a flag's 8: the same 3:2)
  geo::flags::Result r = geo::flags::buildFlags(m.placed, rect, [&terrain](double x, double z) { return terrain.heightAt(x, z); }, m.segs, std::max(1, m.segs * 3 / 2));
  if (r.nPoles == 0) return;
  if (!r.posts.indices.empty()) {
    Part p; p.name = "flagpoles:" + key; p.mat = "cartoonStatic"; p.pri = 0;  // flags.ts:687 renderingGroupId 3, cartoonMaterial 'cartoonStatic'
    p.d = pack(r.posts, true);
    out.parts.push_back(std::move(p));
  }
  if (!r.cloth.indices.empty()) {
    // the gust sway rides in the colour's r (the TS colour is white and unread): metres along the vertex normal, scaled by the wind tunable
    for (size_t i = 0; i < r.sway.size(); i++) r.cloth.colors[i * 4] = r.sway[i] * m.wind;
    Part p; p.name = "flags:" + key; p.mat = "flags"; p.pri = 0;
    p.d = pack(r.cloth, false);
    out.parts.push_back(std::move(p));
  }
  m.nTiles++; m.nPoles += r.nPoles; m.nFlags += r.nFlags; m.nStreamers += r.nStreamers; m.nTris += (long)(r.posts.indices.size() + r.cloth.indices.size()) / 3;
  if (m.debug || envOn("GP_FLAGDEBUG"))
    std::fprintf(stderr, "[flags] %s: %d poles %d flags %d streamers (total %ld poles, %ld tiles)\n", key.c_str(), r.nPoles, r.nFlags, r.nStreamers, m.nPoles.load(), m.nTiles.load());
}
}  // namespace gp
