// landmarks/sf/sutro-base.ts — sutroBunker, sutroBunkerPanels. `// sutro-base.ts:N`.
#pragma once
#include <string>
#include "kit.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "sf_lmt1.hpp"

namespace geo {
namespace sf_lmt5_sutro_base_ts {

constexpr Rgb CONCRETE{0.4, 0.4, 0.39};  // sutro-base.ts:21
constexpr Rgb SLOT{0.12, 0.13, 0.14};
constexpr Rgb PANEL{0.9, 0.92, 0.92};
constexpr Rgb FRAME{0.62, 0.63, 0.64};

// sutro-base.ts:26
inline void sutroBunker(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 2 ? fit.height : 12;
  const double slotAt = H * 0.62;
  TowerSpec s;
  s.height = H;
  {
    Tier t = lmt1::mkTier(std::max(0.5, slotAt - 0.8), lmt1::TFB(FaceKind::blank, CONCRETE).mat("concrete"));
    s.tiers.push_back(t);
  }
  {
    Tier t = lmt1::mkTier(std::min(H - 0.6, slotAt + 0.7), lmt1::TFB(FaceKind::bands, CONCRETE).mat("concrete").glass(SLOT).solid(0.15).floor(1.5));
    s.tiers.push_back(t);
  }
  {
    Tier t = lmt1::mkTier(H, lmt1::TFB(FaceKind::blank, CONCRETE).mat("concrete"));
    TierCornice c; c.depth = 0.15; c.height = 0.3; c.colour = CONCRETE;
    t.cornice = c;
    s.tiers.push_back(t);
  }
  s.roof = Rgb{0.42, 0.41, 0.39};
  tower(out, fit, s);
}

// sutro-base.ts:41
inline void sutroBunkerPanels(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 1 ? fit.height : 2;
  TowerSpec s;
  s.height = H;
  Tier t = lmt1::mkTier(H, lmt1::TFB(FaceKind::fins, PANEL).mat("metal").glass(Rgb{0.84, 0.86, 0.87}).pitch(0.9).solid(0.6).depth(0.06).floor(H));
  TierCornice c; c.depth = 0.12; c.height = 0.18; c.colour = FRAME;
  t.cornice = c;
  s.tiers.push_back(t);
  s.roof = Rgb{0.45, 0.45, 0.44};
  tower(out, fit, s);
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "sutroBunker") sutroBunker(out, f);
  else if (k == "sutroBunkerPanels") sutroBunkerPanels(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "sutroBunker" || k == "sutroBunkerPanels"; }

}  // namespace sf_lmt5_sutro_base_ts
}  // namespace geo
