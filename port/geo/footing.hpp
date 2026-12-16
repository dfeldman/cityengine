// footing.hpp — src/map/footing.ts: where a building's walls meet the ground (buildingFoot, buildingFooting) and simplifyRing.
// `// footing.ts:<line>` marks where each piece starts in the TS.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "package.hpp"

namespace geo {

struct Footing { double foot = 0, pad = 0; };

// footing.ts:23 The foot, and the pad — the ground at the centre — which the renderer's shadow also needs.
inline Footing buildingFooting(const Ring& ring, const std::function<double(double, double)>& heightAt) {
  double padX = 0;
  double padZ = 0;
  std::vector<double> under;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& q = ring[i];
    padX += q.x;
    padZ += q.z;
    const P2& n2 = ring[(i + 1) % ring.size()];
    const double n = jsMax(1, jsMin(32, std::ceil(jsHypot({n2.x - q.x, n2.z - q.z}) / 4)));
    for (int k = 0; k < n; k++) {
      under.push_back(heightAt(q.x + ((n2.x - q.x) * k) / n, q.z + ((n2.z - q.z) * k) / n));
    }
  }
  std::stable_sort(under.begin(), under.end(), [](double a, double b) { return a - b < 0; });
  const double lowest = under.size() < 8 ? under[0] : under[(size_t)std::floor((double)under.size() * 0.15)];
  const double pad = heightAt(padX / (double)ring.size(), padZ / (double)ring.size());
  return {jsMin(pad, lowest) - 0.3, pad};
}

// footing.ts:14
inline double buildingFoot(const Ring& ring, const std::function<double(double, double)>& heightAt) { return buildingFooting(ring, heightAt).foot; }

// footing.ts:50 A footprint with its curves straightened into chords (Douglas–Peucker, tol m): every sharp corner stays.
inline Ring simplifyRing(const Ring& ring, double tol = 0.35) {
  if (ring.size() < 8) return ring;
  auto dist = [](const P2& p, const P2& a, const P2& b) -> double {
    const double dx = b.x - a.x;
    const double dz = b.z - a.z;
    const double l2 = jsOr1Eps(dx * dx + dz * dz);
    const double t = jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / l2));
    return jsHypot({a.x + dx * t - p.x, a.z + dz * t - p.z});
  };
  std::vector<uint8_t> keep(ring.size(), 0);
  // split the closed ring at vertex 0 and the vertex farthest from it
  size_t far = 0;
  double fd = -1;
  for (size_t i = 1; i < ring.size(); i++) {
    const double d = jsHypot({ring[i].x - ring[0].x, ring[i].z - ring[0].z});
    if (d > fd) { fd = d; far = i; }
  }
  keep[0] = 1;
  keep[far] = 1;
  std::vector<std::pair<size_t, size_t>> stack{{0, far}, {far, ring.size()}};
  while (!stack.empty()) {
    const auto [i0, i1] = stack.back();
    stack.pop_back();
    const P2& a = ring[i0];
    const P2& b = ring[i1 % ring.size()];
    long best = -1;
    double bd = tol;
    for (size_t i = i0 + 1; i < i1; i++) {
      const double d = dist(ring[i], a, b);
      if (d > bd) { bd = d; best = (long)i; }
    }
    if (best >= 0) {
      keep[(size_t)best] = 1;
      stack.push_back({i0, (size_t)best});
      stack.push_back({(size_t)best, i1});
    }
  }
  Ring out;
  for (size_t i = 0; i < ring.size(); i++) if (keep[i]) out.push_back(ring[i]);
  return out.size() >= 3 ? out : ring;
}

}  // namespace geo
