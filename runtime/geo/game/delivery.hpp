// delivery.hpp — src/game/delivery.ts (the delivery game's logic: offer, accept, pickup, drop-off, next job), line by line, Godot-free. `// delivery.ts:N` tags.
// What the hands-off rider's route IS: on the platform the mode is 'trainer' (modes.ts: autoAccept 12 s), so every offer is taken and the job's stops are the GPS
// destinations one after another (game.ts routeTo). Not ported: `rate` (stars, pay: no effect on the next destination; the level comes from the delivered count) and the line tables.
// The RNG is delivery.ts `rng` (mulberry32); the TS seeds it with Date.now(), here the caller gives the seed.
#pragma once
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "../tile.hpp"

namespace geo {
namespace game {

// delivery.ts:50-90 types
struct Item { std::string name, emoji, blurb; bool fragile = false; };
struct Source { std::string id, name, kind, blurb; double x = 0, z = 0; std::vector<Item> items; };
struct Stop {
  double buildingId = 0;
  double x = 0, z = 0;
  Flat ring;
  std::string label;
  bool far = false;
  std::optional<double> height, baseY;
};
struct Job {
  int id = 0;
  Stop pickup, dropoff;
  double metres = 0;
  const Source* source = nullptr;  // the config's own (stable: DeliveryConfig::sources is not touched after construction)
  const Item* item = nullptr;
};

constexpr double CROSSING_BY_LEVEL[5] = {0, 0, 0.1, 0.35, 1};  // :96
constexpr int CROSSING_LEVEL = 5;
enum class Phase { idle, offered, toPickup, toDropoff };

struct DeliveryEvent {
  enum Kind { offer, offerExpired, declined, accepted, pickedUp, delivered, stopMoved, spoiled, forfeit, eaten } kind = offer;
  Job job;
  double seconds = 0;
  int bumps = 0;
  bool dropoffStop = false;  // stopMoved: stop === 'dropoff'
};

struct Crossing {
  std::string name;
  struct From { double x = 0, z = 0, r = 0; } from;
  struct Place { std::string name; double x = 0, z = 0; };
  std::vector<Place> places;
  double chance = 0;
};

// :140 DeliveryConfig / :170 DEFAULTS
struct DeliveryConfig {
  double radius = 600, minHop = 120, maxHop = 280, arrive = 26, labelReach = 70;
  std::vector<Crossing> crossings;
  double firstOffer = 8, offerLasts = 30;
  std::optional<double> autoAccept;
  std::vector<Source> sources;
  double sourceReach = 1500;
  std::vector<double> levels = {500, 900, 1400, 2000, 3000};
  double afterDecline = 45, afterDelivery = 8;
};

struct BuildingRef { double id = 0; const Flat* ring = nullptr; std::optional<double> height, baseY; };

// :27 DeliveryWorld
struct DeliveryWorld {
  std::function<std::vector<BuildingRef>(double, double, double)> buildingsNear;
  std::function<std::optional<std::pair<std::string, double>>(double, double, double)> junctionNear;  // name, d
  std::function<double(const Flat&)> streetDistance;                                                   // optional
  std::function<bool(double, double)> builtAt;                                                         // optional
  std::function<std::optional<std::string>(double, double)> nameAt;                                    // optional
};

// :119 rng (mulberry32 over uint32: Math.imul / >>> 0 are mod-2^32)
struct DeliveryRng {
  uint32_t a;
  explicit DeliveryRng(double seed) : a((uint32_t)toInt32(seed)) {}
  double operator()() {
    a = a + 0x6d2b79f5u;
    uint32_t t = (a ^ (a >> 15)) * (a | 1u);  // imul(t ^ (t >>> 15), t | 1), t = a
    const uint32_t u = (t ^ (t >> 7)) * (t | 61u);
    t ^= t + u;
    return (double)((t ^ (t >> 14))) / 4294967296.0;
  }
};

inline Point ringCentre(const Flat& ring) {  // :131 centre
  double x = 0, z = 0;
  const double n = (double)ring.size() / 2;
  for (size_t i = 0; i < ring.size(); i += 2) { x += ring[i]; z += ring[i + 1]; }
  return {x / n, z / n};
}
inline double ringArea(const Flat& ring) {  // :143 area
  double a = 0;
  for (size_t i = 0, j = ring.size() - 2; i < ring.size(); j = i, i += 2) a += ring[j] * ring[i + 1] - ring[i] * ring[j + 1];
  return std::fabs(a) / 2;
}
inline bool ringInside(const Flat& r, double x, double z) {  // :150 inside
  bool o = false;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
    if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
  }
  return o;
}
inline double distanceToRingD(const Flat& ring, double x, double z) {  // :159 distanceToRing
  if (ringInside(ring, x, z)) return 0;
  double best = INFINITY;
  for (size_t i = 0, j = ring.size() - 2; i < ring.size(); j = i, i += 2) {
    const double ax = ring[j], az = ring[j + 1];
    const double dx = ring[i] - ax, dz = ring[i + 1] - az;
    const double q = dx * dx + dz * dz;
    const double l2 = (q == 0 || std::isnan(q)) ? 1e-9 : q;  // `|| 1e-9`
    const double t = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / l2));
    best = jsMin(best, jsHypot({ax + dx * t - x, az + dz * t - z}));
  }
  return best;
}

class Delivery {
 public:
  DeliveryWorld world;
  DeliveryConfig cfg;
  DeliveryRng r;
  double t = 0, nextOfferAt;
  double offeredAt = 0, startedAt = 0;
  int bumps = 0, jobs = 0;
  Phase phase = Phase::idle;
  std::optional<Job> job;
  int level = 1;
  double settleAt = 0;

  Delivery(DeliveryWorld w, DeliveryConfig c, double seed) : world(std::move(w)), cfg(std::move(c)), r(seed), nextOfferAt(cfg.firstOffer) {}

  // :279 elapsed / :282 target
  std::optional<double> elapsed() const { return phase == Phase::toPickup || phase == Phase::toDropoff ? std::optional<double>(t - startedAt) : std::nullopt; }
  const Stop* target() const {
    if (!job) return nullptr;
    return phase == Phase::toPickup ? &job->pickup : phase == Phase::toDropoff ? &job->dropoff : nullptr;
  }

  // :290 update
  std::vector<DeliveryEvent> update(double dt, Point at) {
    t += dt;
    std::vector<DeliveryEvent> out;
    auto ev = [&](DeliveryEvent::Kind k) { DeliveryEvent e; e.kind = k; e.job = *job; return e; };
    if (phase == Phase::idle && t >= nextOfferAt) {
      std::optional<Job> j = makeJob(at);
      if (j) {
        job = j; phase = Phase::offered; offeredAt = t;
        out.push_back(ev(DeliveryEvent::offer));
      } else nextOfferAt = t + 5;
    } else if (phase == Phase::offered && cfg.autoAccept && t - offeredAt > *cfg.autoAccept) {
      auto a = accept(); out.insert(out.end(), a.begin(), a.end());
    } else if (phase == Phase::offered && t - offeredAt > cfg.offerLasts) {
      out.push_back(ev(DeliveryEvent::offerExpired));
      reset(cfg.afterDecline);
    } else if ((phase == Phase::offered || phase == Phase::toPickup) && job->pickup.far && settle(*job, false)) {
      DeliveryEvent e = ev(DeliveryEvent::stopMoved); e.dropoffStop = false; out.push_back(e);
    } else if (phase == Phase::toDropoff && job->dropoff.far && settle(*job, true)) {
      DeliveryEvent e = ev(DeliveryEvent::stopMoved); e.dropoffStop = true; out.push_back(e);
    } else if (phase == Phase::toPickup && arrived(job->pickup, at)) {
      phase = Phase::toDropoff;
      out.push_back(ev(DeliveryEvent::pickedUp));
    } else if (phase == Phase::toDropoff && arrived(job->dropoff, at)) {
      DeliveryEvent e = ev(DeliveryEvent::delivered); e.seconds = t - startedAt; e.bumps = bumps; out.push_back(e);
      reset(cfg.afterDelivery);
    }
    return out;
  }

  std::vector<DeliveryEvent> accept() {  // :326
    if (phase != Phase::offered || !job) return {};
    phase = Phase::toPickup; startedAt = t; bumps = 0;
    DeliveryEvent e; e.kind = DeliveryEvent::accepted; e.job = *job;
    return {e};
  }
  std::vector<DeliveryEvent> decline() {  // :334
    if (phase != Phase::offered || !job) return {};
    DeliveryEvent e; e.kind = DeliveryEvent::declined; e.job = *job;
    reset(cfg.afterDecline);
    return {e};
  }
  // :390 eat
  std::vector<DeliveryEvent> eat() {
    if (phase != Phase::toDropoff || !job) return {};
    DeliveryEvent e; e.kind = DeliveryEvent::eaten; e.job = *job; e.seconds = t - startedAt;
    reset(cfg.afterDelivery);
    return {e};
  }
  // :400 forfeit
  std::vector<DeliveryEvent> forfeit() {
    if (!job || phase == Phase::idle) return {};
    DeliveryEvent e; e.kind = DeliveryEvent::forfeit; e.job = *job;
    reset(cfg.afterDecline);
    return {e};
  }
  // :414 collided
  std::vector<DeliveryEvent> collided() {
    if (phase == Phase::toPickup || phase == Phase::toDropoff) bumps++;
    if (phase != Phase::toDropoff || !job || !job->item || !job->item->fragile) return {};
    DeliveryEvent e; e.kind = DeliveryEvent::spoiled; e.job = *job;
    reset(cfg.afterDecline);
    return {e};
  }

 private:
  void reset(double wait) { phase = Phase::idle; job.reset(); nextOfferAt = t + wait; }  // :341
  bool arrived(const Stop& s, Point at) const { return distanceToRingD(s.ring, at.x, at.z) <= cfg.arrive; }  // :347

  std::optional<Stop> stopAt(const BuildingRef& b, bool named = true) {  // :352
    const Flat& ring = *b.ring;
    if (ring.size() < 6) return std::nullopt;
    const double a = ringArea(ring);
    if (a < 60 || a > 20000) return std::nullopt;
    const Point c = ringCentre(ring);
    if (world.streetDistance && world.streetDistance(ring) > cfg.arrive - 4) return std::nullopt;
    std::optional<std::pair<std::string, double>> j;
    if (named) j = world.junctionNear(c.x, c.z, cfg.labelReach);
    if (named && !j) return std::nullopt;
    Stop s;
    s.buildingId = b.id; s.x = c.x; s.z = c.z; s.ring = ring; s.label = j ? j->first : "";
    if (b.height) s.height = b.height;
    if (b.baseY) s.baseY = b.baseY;
    return s;
  }

  Stop farStop(const std::string& name, double px, double pz) {  // :365
    if (auto s = nearestStop(px, pz)) { s->label = name; return *s; }
    const double h = 8;
    Stop s;
    s.buildingId = -1; s.x = px; s.z = pz; s.label = name; s.far = true;
    s.ring = {px - h, pz - h, px + h, pz - h, px + h, pz + h, px - h, pz + h};
    return s;
  }

  std::optional<Stop> nearestStop(double px, double pz) {  // :374
    std::optional<Stop> best;
    double bd = INFINITY;
    for (const BuildingRef& b : world.buildingsNear(px, pz, 90)) {
      auto s = stopAt(b, false);
      if (!s) continue;
      const double d = jsHypot({s->x - px, s->z - pz});
      if (d < bd) { bd = d; best = s; }
    }
    return best;
  }

  bool settle(Job& j, bool dropoff) {  // :386
    if (t < settleAt) return false;
    settleAt = t + 1;
    Stop& cur = dropoff ? j.dropoff : j.pickup;
    auto s = nearestStop(cur.x, cur.z);
    if (!s) return false;
    s->label = cur.label;
    cur = *s;
    return true;
  }

  // :425 kitchenJob
  std::optional<Job> kitchenJob(Point at) {
    struct C { const Source* src; double d; };
    std::vector<C> near;
    for (const Source& s : cfg.sources) {
      const double d = jsHypot({s.x - at.x, s.z - at.z});
      if (d <= cfg.sourceReach && !s.items.empty()) near.push_back({&s, d});
    }
    std::stable_sort(near.begin(), near.end(), [](const C& a, const C& b) { return (a.d - b.d) < 0; });
    if (near.size() > 4) near.resize(4);
    if (near.empty()) return std::nullopt;
    const C pickedC = near[(size_t)std::floor(r() * (double)near.size())];
    const Source& src = *pickedC.src;
    const double d = pickedC.d;
    const Stop pickup = farStop(src.name, src.x, src.z);
    const double hi = cfg.levels[(size_t)jsMax(0, jsMin((double)cfg.levels.size() - 1, level - 1))];
    const double lo = jsMax(cfg.minHop, hi / 3);
    const Item& item = src.items[(size_t)std::floor(r() * (double)src.items.size())];
    auto make = [&](const Stop& dropoff) {
      Job j;
      j.id = ++jobs; j.pickup = pickup; j.dropoff = dropoff;
      j.metres = d + jsHypot({dropoff.x - src.x, dropoff.z - src.z});
      j.source = &src; j.item = &item;
      return j;
    };
    const std::vector<BuildingRef> pool = world.buildingsNear(src.x, src.z, hi);
    for (int tries = 0; tries < 60 && !pool.empty(); tries++) {
      const BuildingRef& b = pool[(size_t)std::floor(r() * (double)pool.size())];
      const Point c = ringCentre(*b.ring);
      const double dd = jsHypot({c.x - src.x, c.z - src.z});
      if (dd < lo || dd > hi) continue;
      auto stop = stopAt(b);
      if (stop && stop->label != pickup.label) return make(*stop);
    }
    for (int tries = 0; tries < 40; tries++) {
      const double a = r() * M_PI * 2;
      const double dd = lo + (hi - lo) * r();
      const double x = src.x + jsSin(a) * dd;
      const double z = src.z + jsCos(a) * dd;
      if (world.builtAt && !world.builtAt(x, z)) continue;
      std::optional<std::string> nm = world.nameAt ? world.nameAt(x, z) : std::nullopt;
      return make(farStop(nm ? *nm : "a doorstep across town", x, z));
    }
    return std::nullopt;
  }

  // :464 crossingJob
  std::optional<Job> crossingJob(Point at) {
    for (const Crossing& c : cfg.crossings) {
      const double scale = CROSSING_BY_LEVEL[(size_t)jsMax(0, jsMin(CROSSING_LEVEL - 1, level - 1))];
      if (jsHypot({at.x - c.from.x, at.z - c.from.z}) > c.from.r || r() >= c.chance * scale) continue;
      const std::vector<BuildingRef> pool = world.buildingsNear(at.x, at.z, cfg.maxHop);
      for (int tries = 0; tries < 40 && !pool.empty(); tries++) {
        const BuildingRef& pb = pool[(size_t)std::floor(r() * (double)pool.size())];
        const Point pc = ringCentre(*pb.ring);
        const double d = jsHypot({pc.x - at.x, pc.z - at.z});
        if (d < cfg.minHop || d > cfg.maxHop) continue;
        auto pickup = stopAt(pb);
        if (!pickup) continue;
        const Crossing::Place& place = c.places[(size_t)std::floor(r() * (double)c.places.size())];
        Job j;
        j.id = ++jobs; j.pickup = *pickup; j.dropoff = farStop(place.name, place.x, place.z);
        j.metres = d + jsHypot({place.x - pc.x, place.z - pc.z});
        return j;
      }
    }
    return std::nullopt;
  }

 public:
  // :484 makeJob
  std::optional<Job> makeJob(Point at) {
    const auto pj0 = std::chrono::steady_clock::now();
    auto pj = [&](const char* what) { if (std::getenv("GP_PROFILE")) std::fprintf(stderr, "GP_PROFILE makeJob %s at %.1f ms\n", what, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - pj0).count()); };
    if (auto across = crossingJob(at)) return across;
    pj("crossingJob");
    if (auto kitchen = kitchenJob(at)) { pj("kitchenJob (found)"); return kitchen; }
    pj("kitchenJob (none)");
    const std::vector<BuildingRef> pool = world.buildingsNear(at.x, at.z, cfg.radius);
    pj("buildingsNear");
    if (pool.size() < 2) return std::nullopt;
    auto pick = [&]() -> const BuildingRef& { return pool[(size_t)std::floor(r() * (double)pool.size())]; };
    auto within = [](double x, double z, double cx, double cz, double lo, double hi) {
      const double d = jsHypot({x - cx, z - cz});
      return d >= lo && d <= hi;
    };
    for (int tries = 0; tries < 60; tries++) {
      const BuildingRef& pb = pick();
      const Point pc = ringCentre(*pb.ring);
      if (!within(pc.x, pc.z, at.x, at.z, cfg.minHop, cfg.maxHop)) continue;
      auto pickup = stopAt(pb);
      if (!pickup) continue;
      for (int k = 0; k < 40; k++) {
        const BuildingRef& db = pick();
        if (db.id == pb.id) continue;
        const Point dc = ringCentre(*db.ring);
        if (!within(dc.x, dc.z, pc.x, pc.z, cfg.minHop, cfg.maxHop) || jsHypot({dc.x - at.x, dc.z - at.z}) > cfg.radius) continue;
        auto dropoff = stopAt(db);
        if (!dropoff || dropoff->label == pickup->label) continue;
        Job j;
        j.id = ++jobs; j.pickup = *pickup; j.dropoff = *dropoff;
        j.metres = jsHypot({pc.x - at.x, pc.z - at.z}) + jsHypot({dc.x - pc.x, dc.z - pc.z});
        pj("pairs (found)");
        return j;
      }
    }
    return std::nullopt;
  }
};

}  // namespace game
}  // namespace geo
