#pragma once
// base/mem_cap.hpp — what the memory cap asks of everybody (engine/app/memcap.cpp decides, once a second). 0: nothing; 1: no margins of data kept; 2: a tile's build and its meshes one after
// the other, meshes nobody has drawn for a while packed; 3: large pictures and statues fewer; 4: the system warned. The tiles round the rider are never let go.
#include <algorithm>
#include <atomic>
namespace geo::memcap {
inline std::atomic<int> level{0}, trim{0};   // trim: MB of free heap still to hand back to the system, by the tile thread, a small piece at a time; -1: all of it
inline std::atomic<bool> warned{false};      // set by the system's own low memory warning (platform_apple.mm)
inline std::atomic<bool> packs{false};      // LOW and MIDDLE pack meshes nobody sees, the full game never
inline std::atomic<bool> lean{false};       // the lowest preset under the cap: pictures of 2048 and more without their largest level from the start
inline std::atomic<bool> tiny{false};       // a phone's browser (tune/web-phone.conf): light shaders only, no picture above 512, no far blocks, no greens
inline std::atomic<double> trimWorst{0}, trimGot{0};   // ms of the longest piece handed back; MB handed back in all
inline std::atomic<bool> phone{false};      // the cap is at work: long unseen meshes are packed also at level 0
inline double keep(double rings) { return level >= 1 ? 0 : rings; }
inline int fewer(int n) { return level >= 3 && n > 1 ? std::max(1, n / 2) : n; }
/** What the cap decides, once a second, from what is used and what the system leaves (tests/mem_ladder_test.cpp rides it through made-up hours). MB and seconds. */
struct Ladder {
  double near = 0.93, reserve = 350, danger = 140, back = 0.93, settleS = 8, calmS = 45, calmMostS = 600, warnShare = 0.85, floor = 900, againS = 20, trimMB = 96, trimS = 12, roomS = 60, roomMB = 100;
  int level = 0, trim = 0; double sticky = 1e9, budget = 0; const char* why = nullptr;   // out: the rung, heap to hand back now (-1: all), the lowered budget, what happened
  double settle = 0, calm = 0, wait = 0, trimmed = -1e9, warnAt = -1e9, warnUsed = 1e9, again = 0, roomy = 0, now = 0; int over = 0; bool stepped = false;
  void step(double t, double used, double left, bool known, double base, bool warned) {
    if (wait <= 0) wait = calmS; if (again <= 0) again = againS; const double dt = now > 0 ? std::min(5.0, t - now) : 1; now = t; trim = 0; why = nullptr;
    budget = std::min(base, sticky); if (known) budget = std::min(budget, used + left - reserve);
    if ((warned || (known && left < danger)) && t - warnAt > again) {
      // once more, and what we did last time gained nothing: ask less often, and do not lower the budget for it
      const bool higher = used < warnUsed * 0.95 || used > warnUsed * 1.03 || warnUsed > 1e8; again = t - warnAt < again * 4 && !higher ? std::min(600.0, again * 2) : againS;
      if (warnUsed > 1e8 || used > warnUsed * 1.03) sticky = std::max(floor, std::min(sticky, used * warnShare)); warnUsed = used; warnAt = t; level = 4; trim = -1; trimmed = t; settle = t + settleS; calm = roomy = 0; over = 0; stepped = true; why = warned ? "WARNING" : "DANGER"; return;
    }
    // room again for a while: the lowered budget rises, step by step, until it is the preset's
    roomy = sticky < 1e8 && t - warnAt > roomS && (!known || left > reserve + roomMB) ? roomy + dt : 0; if (roomy >= roomS) { roomy = 0; sticky += roomMB; if (sticky >= base) sticky = 1e9, warnUsed = 1e9; why = "room"; }
    if (stepped && t >= settle) { stepped = false; why = "after"; if (level == 4) level = 3; }   // the last rung is a moment, not a state
    if (level == 0 && used > budget * near && t - trimmed > trimS) { trim = (int)trimMB; trimmed = t; }   // free heap first: it costs nothing that anybody sees
    if (t < settle) return; over = used > budget ? over + 1 : 0;
    if (over >= (level ? 2 : 25)) { calm = 0; if (t - trimmed > trimS) { trim = (int)trimMB; trimmed = t; } if (level < 3) { level++; wait = std::min(calmMostS, wait * 1.3); settle = t + settleS; stepped = true; why = "over"; } return; }
    if (level > 0 && used < budget * back) { if ((calm += dt) >= wait) { calm = 0; level--; settle = t + settleS; why = "back"; } } else calm = 0;
  }
};
}  // namespace geo::memcap
