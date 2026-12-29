// ad_plan_test: geo/ad_plan.hpp. From the repo root: bin/ad_plan_test [city …]
//   counts, over the shelters, panels, billboards and columns of the city, the ads that hang again within 300 m: by the old rule (the place's own number) and by the plan
#include <cstdio>
#include <fstream>
#include <iterator>
#include "../geo/city_data.hpp"
#include "../geo/ad_plan.hpp"
using namespace geo;
int main(int argc, char** argv) {
  std::vector<std::string> cs(argv + 1, argv + argc); if (cs.empty()) cs = {"san-francisco", "paris-centre"}; int bad = 0;
  for (const std::string& c : cs) {
    CityData cd; cd.load(".", c, 0, 0, 60); const std::string set = geo::profile::isParisLook(*cd.profile) ? "paris" : "sf"; std::vector<ad_plan::Ad> ads; std::map<std::string, std::vector<int>> by;
    const Json j = Json::parse(cityReadFile("src/city/affiches/" + set + ".json")); const auto str = [](const Json& e, const char* k) { const Json* v = e.find(k); return v && v->type == Json::Str ? v->s : std::string(); };
    for (const Json& e : j.a) { ads.push_back({str(e, "family"), str(e, "kind"), str(e, "topic")}); by[ads.back().family].push_back((int)ads.size() - 1); by[ads.back().family + ":" + ads.back().kind].push_back((int)ads.size() - 1); }
    ad_plan::Plan p, q; p.quarters = q.quarters = cd.profile->places<places::AdQuarters>().quarters; p.build(ads, set, cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n, cd.tiles); q.build(ads, set, p.lat0, p.lon0, cd.tiles); bool same = p.spots.size() == q.spots.size(); for (size_t i = 0; same && i < p.spots.size(); i++) same = p.spots[i].wear == q.spots[i].wear;
    const auto count = [&](bool old) { std::map<std::string, std::array<long, 3>> r; std::map<std::pair<int, int>, std::vector<std::array<double, 3>>> sq; std::vector<std::array<double, 3>> all;
      for (const auto& s : p.spots) for (size_t k = 0; k < s.wear.size(); k++) { int a = s.wear[k]; if (old) { const auto& l = s.family == "portrait" && set == "paris" && s.wear.size() > 2 ? by[s.family + ":event"] : by[s.family]; const int32_t rx = (int32_t)std::lround(s.x * 7), rm = (int32_t)((uint32_t)std::lround(s.z * 13) * 2654435761u); const uint32_t here = (uint32_t)(rx ^ rm) * 2246822507u; a = l[(((uint32_t)std::lround(s.x * 7 + s.z * 13) + (uint32_t)k * 3) ^ here) % l.size()]; } all.push_back({s.x, s.z, (double)a}); }
      long again = 0, topic = 0; std::map<std::string, long> twice; for (const auto& a : all) sq[{ad_plan::Hung::c(a[0]), ad_plan::Hung::c(a[1])}].push_back(a);
      for (const auto& a : all) { int n = 0, t = 0; for (int i = -1; i < 2; i++) for (int k = -1; k < 2; k++) if (auto s = sq.find({ad_plan::Hung::c(a[0]) + i, ad_plan::Hung::c(a[1]) + k}); s != sq.end()) for (const auto& b : s->second) { const double d = std::hypot(a[0] - b[0], a[1] - b[1]); n += d < ad_plan::APART && a[2] == b[2]; t += d < 30 && ads[(size_t)a[2]].topic == ads[(size_t)b[2]].topic; } if (n > 1 && !old) twice[ads[(size_t)a[2]].family]++; again += n > 1; topic += t > 1; }
      std::printf("%s %s: %zu faces, %ld with the same ad within 300 m, %ld beside one on the same subject (30 m)\n", c.c_str(), old ? "before" : "after", all.size(), again, topic); for (auto& [f, n] : twice) std::printf("   twice: %s %ld\n", f.c_str(), n); return again; };
    const long a = count(true), b = count(false); if (b > a || !same) bad++; std::printf("  %zu places, the same twice over: %s\n", p.spots.size(), same ? "yes" : "NO");
  }
  return bad;
}
