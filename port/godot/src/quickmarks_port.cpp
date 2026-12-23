// quickmarks_port.cpp — see quickmarks_port.h. Counterparts: render/quickmarks.ts (geo/quickmarks.hpp), render/metrosigns.ts (geo/metrosigns.hpp).
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "quickmarks_port.h"
#include <cstdlib>
#include <godot_cpp/variant/utility_functions.hpp>
#include "quality.h"
#include "../../geo/quickmarks.hpp"
#include "../../geo/metrosigns.hpp"
#include "../../geo/city_clutter.hpp"
#include "../../geo/guimard_sites.hpp"
#include "../../geo/rail_gaps.hpp"

namespace gp {
using namespace godot;

void QuickMarksBuilder::init(const geo::CityData& d, geo::City& c) {
  cd = &d; city = &c;
  const gq::Cfg& q = gq::cfg();
  doQuick = q.quickmarks != 0;
  doMetro = q.metroSigns != 0;
  paris = d.index["region"].type == geo::Json::Str && d.index["region"].s == "paris";  // quickmarks.ts: region === 'paris'
  if (d.proj) geo::j6(c).railGapAt = geo::railGapTest(*d.proj);   // game.ts:648, before any tile draws its railings
  // game.ts:643 which Paris metro entrances are Guimard's own (guimard-sites.ts), before any tile places its furniture (city_clutter.hpp reads j6.guimardAt/ediculeAt)
  const geo::Json& metro = c.region["pointFurniture"]["metro"];
  if (gq::cfg().guimardSites != 0 && !getenv("GP_NOGUIMARDSITES") && d.proj && metro.type == geo::Json::Str && metro.s == "guimard") {
    geo::J6State& S = geo::j6(c);
    S.guimardAt = geo::guimard::guimardTest(*d.proj);
    S.canopyAt = geo::guimard::guimardTest(*d.proj, 12, geo::guimard::GUIMARD_CANOPIES());
    S.ediculeAt = geo::guimard::guimardTest(*d.proj, 8, geo::guimard::GUIMARD_EDICULES());
    std::fprintf(stderr, "[guimard] %d Guimard sites, %d edicule\n", (int)geo::guimard::GUIMARD_SITES().size(), (int)geo::guimard::GUIMARD_EDICULES().size());
  }
}

void QuickMarksBuilder::tile(const std::string& key, TileGround& out) {
  const geo::TileData* td = cd->tileAt(key);
  if (!td) return;
  geo::Near near;
  near.key = key;
  near.tile = td;
  const geo::quickmarks::HeightAt heightAt = [this](double x, double z) { return city->terrain->heightAt(x, z); };
  if (doQuick) {
    const geo::MeshBuilder m = geo::quickmarks::build(near, heightAt, paris);
    if (getenv("GP_QMDEBUG")) UtilityFunctions::print(String("QMDEBUG ") + key.c_str() + " pois=" + String::num_int64(td->pois.size()) + " lm=" + String::num_int64(td->landmarks.size()) + " tris=" + String::num_int64(m.indices.size() / 3));
    if (!m.indices.empty()) { Part p; p.name = "quickmarks:" + key; p.mat = "cartoonLandmark"; p.d = pack(m, true); out.parts.push_back(std::move(p)); }
  }
  if (doMetro) {
    // metrosigns.ts: city.guimardAt ?? (() => true), and city.metroSpot.get(`${x},${z}`) ?? null (clutter's J6 state)
    geo::J6State& S = geo::j6(*city);
    const geo::metrosigns::IsGuimard isGuimard = [&S](double x, double z) { return S.guimardAt ? S.guimardAt(x, z) : true; };
    const geo::metrosigns::SpotAt spot = [&S](double x, double z) -> std::optional<geo::metrosigns::Spot> {
      const auto it = S.metroSpot.find(geo::jsNumberToString(x) + "," + geo::jsNumberToString(z));
      if (it == S.metroSpot.end()) return std::nullopt;
      return geo::metrosigns::Spot{it->second[0], it->second[1], it->second[2]};
    };
    const geo::MeshBuilder m = geo::metrosigns::build(near, heightAt, isGuimard, spot);
    if (!m.indices.empty()) { Part p; p.name = "metrosigns:" + key; p.mat = "metroSign"; p.d = pack(m, false); out.parts.push_back(std::move(p)); }
  }
}
}  // namespace gp
