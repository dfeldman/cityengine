// the memory cap's decisions (base/mem_cap.hpp Ladder) over made-up rides: c++ -std=c++20 -Ibase -Igeo tests/mem_ladder_test.cpp
#include <cstdio>
#include <functional>
#include "mem_cap.hpp"
static int bad = 0; static void want(bool ok, const char* s) { std::printf("%s %s\n", ok ? "ok  " : "BAD ", s); bad += !ok; }
struct Out { int most = 0, last = 0, steps = 0, warns = 0; double sticky = 0; double at3 = 0; };
static Out ride(double limit, double base, int secs, std::function<double(int, int)> used, int warnAt = -1) {   // used(second, rung)
  geo::memcap::Ladder l; Out o; for (int t = 1; t <= secs; t++) { const double u = used(t, l.level); const int was = l.level; l.step(t, u, limit > 0 ? limit - u : 0, limit > 0, base, t == warnAt); o.steps += was != l.level; o.warns += l.level == 4 && was != 4; o.most = std::max(o.most, l.level); o.at3 += l.level >= 3; }
  o.last = l.level; o.sticky = l.sticky; return o;
}
int main() {
  Out o = ride(3000, 1350, 3600, [](int, int) { return 1200.; }); want(o.most == 0, "under the budget: never a rung");
  o = ride(3000, 1350, 3600, [](int t, int l) { return 1200 + (t > 300 && t < 360 ? 250 : 0) - l * 20.; }); want(o.most >= 1 && o.last == 0, "a peak of a minute: up, and back to 0");
  o = ride(3000, 1350, 3600, [](int, int l) { return 1390 - l * 60.; }); want(o.most <= 2 && o.steps <= 24, "a rung frees 60 MB: no flutter"); std::printf("     steps %d, most %d\n", o.steps, o.most);
  o = ride(3000, 1350, 1200, [](int, int l) { return 1200 - l * 20.; }, 300); want(o.most == 4 && o.warns == 1 && o.last == 0 && o.sticky > 1e8, "a warning, room after it: all the way back");
  o = ride(2048, 1350, 3600, [](int, int l) { return 1960 - l * 5.; }); want(o.warns < 12 && o.sticky > 1500, "always in danger, nothing helps: asked less and less often, one lowering"); std::printf("     warnings %d, sticky %.0f\n", o.warns, o.sticky);
  o = ride(0, 1350, 1800, [](int, int l) { return 1200 - l * 20.; }, 300); want(o.last == 0, "what is left is not known: back all the same");
  { geo::memcap::Ladder l; double fr = 300; int most = 0; for (int t = 1; t < 1800; t++) { l.step(t, 1100 + fr, 1500, true, 1350, false); if (l.trim) fr = std::max(0., fr - 48); else fr += 1; most = std::max(most, l.level); } want(most <= 1 && l.level == 0, "only free heap over the budget: trimmed, not cut"); std::printf("     most %d\n", most); }
  return bad;
}
