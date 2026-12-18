// landmarks/sf/prominent.ts — rows said with the tower kit alone (one tower() call each). Line-by-line; `// prominent.ts:N` tags.
#pragma once
#include <algorithm>
#include <optional>
#include <string>
#include "church.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_prominent_ts {

// Builds one row by its key; false when the key is not one of the rows here.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "stRegisTower")
  // prominent.ts:19 stRegisTower
  {
    Fit f = fit; f.height = 148;  // :20
    TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.62, 0.52, 0.42}; bf.glass = Rgb{0.22, 0.25, 0.28}; bf.pitch = 3.2; bf.floor = 6; bf.material = "granite";
    BaseSpec base; base.height = 12; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.86, 0.84, 0.78}; tf0.glass = Rgb{0.28, 0.32, 0.36}; tf0.pitch = 2.0; tf0.floor = 2.9; tf0.solid = 0.45; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 1.4; cr.colour = Rgb{0.82, 0.8, 0.74}; cr.material = "concrete";
    TowerSpec spec; spec.height = 148; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :21
    return true;
  }
  if (key == "holidayInnTower")
  // prominent.ts:47 holidayInnTower
  {
    Fit f = fit; f.height = 101;  // :48
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.72, 0.66, 0.56}; tf0.glass = Rgb{0.24, 0.3, 0.36}; tf0.pitch = 1.8; tf0.floor = 3.0; tf0.solid = 0.6; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = Rgb{0.7, 0.64, 0.55}; cr.material = "concrete";
    TowerSpec spec; spec.height = 101; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :49
    return true;
  }
  if (key == "holidayInnPodium")
  // prominent.ts:57 holidayInnPodium
  {
    Fit f = fit; f.height = 10;  // :58
    TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.84, 0.8, 0.7}; bf.glass = Rgb{0.18, 0.2, 0.22}; bf.pitch = 3.4; bf.floor = 5; bf.material = "concrete";
    BaseSpec base; base.height = 5; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.36, 0.26, 0.2}; tf0.glass = Rgb{0.2, 0.22, 0.25}; tf0.pitch = 3.4; tf0.floor = 5; tf0.solid = 0.45; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 1.0; cr.colour = Rgb{0.86, 0.82, 0.72}; cr.material = "concrete";
    TowerSpec spec; spec.height = 10; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :59
    return true;
  }
  if (key == "somaGrand")
  // prominent.ts:69 somaGrand
  {
    Fit f = fit; f.height = 92;  // :70
    TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.62, 0.6, 0.55}; bf.glass = Rgb{0.42, 0.56, 0.34}; bf.pitch = 3.4; bf.floor = 4.5; bf.material = "glass";
    BaseSpec base; base.height = 18; base.face = bf;
    Tier t0; t0.to = 0.86;
    TowerFace tf0; tf0.kind = FaceKind::bays; tf0.wall = Rgb{0.8, 0.72, 0.6}; tf0.glass = Rgb{0.34, 0.56, 0.58}; tf0.pitch = 4.4; tf0.floor = 3.0; tf0.solid = 0.4; tf0.material = "stucco"; t0.face = tf0;
    Tier t1; t1.to = 1;
    TowerFace tf1; tf1.kind = FaceKind::curtain; tf1.wall = Rgb{0.8, 0.72, 0.6}; tf1.glass = Rgb{0.36, 0.58, 0.6}; tf1.pitch = 2.2; tf1.floor = 3.0; tf1.material = "glass"; t1.face = tf1;
    t1.inset = 2.0;
    Crown cr; cr.kind = "parapet"; cr.height = 1.8; cr.colour = Rgb{0.84, 0.78, 0.68}; cr.material = "stucco";
    TowerSpec spec; spec.height = 92; spec.base = base; spec.tiers = {t0, t1}; spec.crown = cr;
    tower(out, f, spec);  // :71
    return true;
  }
  if (key == "isleHouse")
  // prominent.ts:99 isleHouse
  {
    Fit f = fit; f.height = 67;  // :100
    TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.78, 0.8, 0.8}; bf.glass = Rgb{0.3, 0.38, 0.42}; bf.pitch = 3.2; bf.floor = 3.4; bf.material = "glass";
    BaseSpec base; base.height = 10; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::fins; tf0.wall = Rgb{0.9, 0.9, 0.89}; tf0.glass = Rgb{0.42, 0.46, 0.5}; tf0.pitch = 2.6; tf0.solid = 0.55; tf0.depth = 0.25; tf0.floor = 2.9; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = Rgb{0.9, 0.9, 0.89}; cr.material = "concrete";
    TowerSpec spec; spec.height = 67; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :101
    return true;
  }
  if (key == "oneMissionBay")
  // prominent.ts:122 oneMissionBay
  {
    Fit f = fit; f.height = 58;  // :123
    TowerFace bf; bf.kind = FaceKind::fins; bf.wall = Rgb{0.9, 0.9, 0.88}; bf.glass = Rgb{0.62, 0.64, 0.66}; bf.pitch = 1.2; bf.solid = 0.55; bf.depth = 0.15; bf.floor = 9; bf.material = "metal";
    BaseSpec base; base.height = 9; base.face = bf;
    Tier t0; t0.to = 0.25;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.92, 0.92, 0.9}; tf0.glass = Rgb{0.24, 0.38, 0.42}; tf0.pitch = 2.6; tf0.floor = 3.1; tf0.solid = 0.45; tf0.material = "concrete"; t0.face = tf0;
    Tier t1; t1.to = 1;
    TowerFace tf1; tf1.kind = FaceKind::curtain; tf1.wall = Rgb{0.86, 0.9, 0.9}; tf1.glass = Rgb{0.42, 0.6, 0.62}; tf1.pitch = 1.5; tf1.floor = 3.1; tf1.material = "glass"; t1.face = tf1;
    Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = Rgb{0.9, 0.9, 0.88}; cr.material = "metal";
    TowerSpec spec; spec.height = 58; spec.base = base; spec.tiers = {t0, t1}; spec.crown = cr;
    tower(out, f, spec);  // :124
    return true;
  }
  if (key == "symphonyTowers")
  // prominent.ts:136 symphonyTowers
  {
    Fit f = fit; f.height = 41;  // :137
    TowerFace bf; bf.kind = FaceKind::punched; bf.wall = Rgb{0.78, 0.64, 0.46}; bf.glass = Rgb{0.3, 0.32, 0.34}; bf.pitch = 3.2; bf.floor = 3.5; bf.solid = 0.4; bf.material = "stucco";
    BaseSpec base; base.height = 7; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::bays; tf0.wall = Rgb{0.66, 0.46, 0.28}; tf0.glass = Rgb{0.6, 0.64, 0.66}; tf0.pitch = 4.2; tf0.floor = 3.0; tf0.solid = 0.35; tf0.material = "stucco"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 1.0; cr.colour = Rgb{0.6, 0.62, 0.52}; cr.material = "stucco";
    TowerSpec spec; spec.height = 41; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :138
    return true;
  }
  if (key == "jfkTowers")
  // prominent.ts:147 jfkTowers
  {
    Fit f = fit; f.height = 41;  // :148
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::bands; tf0.wall = Rgb{0.9, 0.89, 0.85}; tf0.glass = Rgb{0.62, 0.42, 0.36}; tf0.floor = 3.2; tf0.solid = 0.42; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = Rgb{0.88, 0.87, 0.84}; cr.material = "concrete";
    TowerSpec spec; spec.height = 41; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :149
    return true;
  }
  if (key == "folsom230")
  // prominent.ts:157 folsom230
  {
    Fit f = fit; f.height = 58;  // :158
    TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.62, 0.6, 0.57}; bf.glass = Rgb{0.16, 0.18, 0.2}; bf.pitch = 5; bf.floor = 6; bf.material = "concrete";
    BaseSpec base; base.height = 6; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.62, 0.42, 0.34}; tf0.glass = Rgb{0.18, 0.3, 0.48}; tf0.pitch = 3.4; tf0.floor = 3.2; tf0.solid = 0.38; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 1.4; cr.colour = Rgb{0.6, 0.4, 0.32}; cr.material = "concrete";
    TowerSpec spec; spec.height = 58; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :159
    return true;
  }
  if (key == "montgomeryGlassCube") {  // prominent.ts:32
    const double H = 17;  // :33
    Fit f = fit; f.height = H;  // :34
    TowerFace tf; tf.kind = FaceKind::curtain; tf.wall = Rgb{0.2, 0.38, 0.34}; tf.glass = Rgb{0.42, 0.66, 0.58}; tf.pitch = 1.6; tf.floor = 5.6; tf.solid = 0.06; tf.material = "glass";
    Tier t0; t0.to = 1; t0.face = tf;
    Crown cr; cr.kind = "parapet"; cr.height = 0.4; cr.colour = Rgb{0.18, 0.34, 0.3}; cr.material = "metal";
    TowerSpec spec; spec.height = H; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :34
    {  // :40
      const Ring ring = towerRing(fit);
      int best = 0;
      for (int i = 0; i < (int)ring.size(); i++) if (edgeAt(ring, i).L > edgeAt(ring, best).L) best = i;
      SignSpec ss; ss.type = "flat"; ss.text = "Fidelity"; ss.h = 0.8; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.96, 0.96, 0.94}; ss.panel = Rgb{0.12, 0.32, 0.26}; ss.lit = "front";  // :42
      SignPlace w; w.ring = ring; w.edge = best; w.y = 4.6; w.along = 0.25;
      sign(out, ss, w);
    }
    return true;
  }
  if (key == "gearyTower") {  // prominent.ts:83
    Fit f = fit; f.height = 84;  // :84
    TowerFace tf; tf.kind = FaceKind::punched; tf.wall = Rgb{0.9, 0.9, 0.88}; tf.glass = Rgb{0.32, 0.38, 0.44}; tf.pitch = 2.1; tf.floor = 3.4; tf.solid = 0.32; tf.material = "concrete";
    Tier t0; t0.to = 1; t0.face = tf;
    Crown cr; cr.kind = "parapet"; cr.height = 1.0; cr.colour = Rgb{0.86, 0.86, 0.84}; cr.material = "concrete";
    TowerSpec spec; spec.height = 84; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :84
    const bool alongX = fit.hx >= fit.hz;  // :91
    const double L = jsMax(fit.hx, fit.hz), W = jsMin(fit.hx, fit.hz);  // :92
    if (alongX) boxAlong(out, -L - 1.6, 45, 0, 2.0, 45, W * 0.55, 0, Rgb{0.5, 0.49, 0.46}, surfaceTag("concrete"));  // :93
    else boxAlong(out, 0, 45, -L - 1.6, W * 0.55, 45, 2.0, 0, Rgb{0.5, 0.49, 0.46}, surfaceTag("concrete"));  // :94
    return true;
  }
  if (key == "pofaHall") {  // prominent.ts:111
    Fit f = fit; f.height = 20;  // :112
    TowerFace tf; tf.kind = FaceKind::fins; tf.wall = Rgb{0.78, 0.68, 0.52}; tf.glass = Rgb{0.7, 0.6, 0.46}; tf.pitch = 6; tf.solid = 0.7; tf.depth = 0.5; tf.floor = 20; tf.material = "concrete";
    Tier t0; t0.to = 1; t0.face = tf;
    Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = Rgb{0.8, 0.7, 0.54}; cr.material = "concrete";
    TowerSpec spec; spec.height = 20; spec.tiers = {t0}; spec.roof = Rgb{0.52, 0.52, 0.5}; spec.crown = cr;
    tower(out, f, spec);  // :112
    return true;
  }
  if (key == "cruiseTerminal27") {  // prominent.ts:169
    const double H = 11;  // :170
    Fit f = fit; f.height = H;  // :171
    TowerFace bf; bf.kind = FaceKind::fins; bf.wall = Rgb{0.7, 0.71, 0.72}; bf.glass = Rgb{0.2, 0.22, 0.24}; bf.pitch = 3.2; bf.solid = 0.7; bf.depth = 0.15; bf.material = "metal";
    BaseSpec base; base.height = 4.6; base.face = bf;
    TowerFace tf; tf.kind = FaceKind::curtain; tf.wall = Rgb{0.22, 0.23, 0.25}; tf.glass = Rgb{0.24, 0.3, 0.34}; tf.pitch = 2.4; tf.floor = 6.4; tf.material = "glass";
    Tier t0; t0.to = 1; t0.face = tf;
    Crown cr; cr.kind = "flat";
    TowerSpec spec; spec.height = H; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :171
    {  // :180 PIER 27 in big orange numerals on the silver panels of each end
      const Ring ring0 = towerRing(fit);
      std::vector<int> ends;
      for (int i = 0; i < (int)ring0.size(); i++) if (edgeAt(ring0, i).L >= 12) ends.push_back(i);
      std::stable_sort(ends.begin(), ends.end(), [&](int p, int q) { return edgeAt(ring0, p).L - edgeAt(ring0, q).L < 0; });
      if (ends.size() > 2) ends.resize(2);
      for (const int i : ends) {  // :182
        SignSpec s1; s1.type = "flat"; s1.text = "27"; s1.h = 2.6; s1.face = "grotesque"; s1.weight = "bold"; s1.colour = Rgb{0.95, 0.42, 0.12}; s1.lit = "front";
        SignPlace w1; w1.ring = ring0; w1.edge = i; w1.y = 2.5; w1.along = 0.3;
        sign(out, s1, w1);
        SignSpec s2; s2.type = "flat"; s2.text = "PIER"; s2.h = 0.7; s2.face = "grotesque"; s2.weight = "bold"; s2.colour = Rgb{0.95, 0.42, 0.12}; s2.lit = "front";  // :184
        SignPlace w2; w2.ring = ring0; w2.edge = i; w2.y = 2.5; w2.along = 0.13;
        sign(out, s2, w2);
        SignSpec s3; s3.type = "flat"; s3.text = "JAMES R. HERMAN CRUISE TERMINAL"; s3.h = 0.32; s3.face = "grotesque"; s3.weight = "bold"; s3.colour = Rgb{0.2, 0.22, 0.25}; s3.lit = "front";  // :185
        SignPlace w3; w3.ring = ring0; w3.edge = i; w3.y = 4.2; w3.along = 0.3;
        sign(out, s3, w3);
      }
    }
    // the roof: one slab, 4 m out past the walls
    const Ring eaves = offsetRing(towerRing(fit), 4);  // :192
    TowerFace rf; rf.kind = FaceKind::blank; rf.wall = Rgb{0.32, 0.33, 0.34}; rf.material = "metal";
    faceBand(out, eaves, H, H + 0.7, rf);  // :193
    capPolygon(out, eaves, H + 0.7, Rgb{0.5, 0.5, 0.5}, surfaceTag("metal"));  // :194
    Ring rev(eaves.rbegin(), eaves.rend());
    capPolygon(out, rev, H, Rgb{0.36, 0.37, 0.38}, surfaceTag("metal"));  // :195
    return true;
  }
  if (key == "cableCarBarn") {  // prominent.ts:198
    const double H = 14;  // :199
    Fit f = fit; f.height = H;  // :200
    TowerFace bf; bf.kind = FaceKind::blank; bf.wall = Rgb{0.32, 0.18, 0.14}; bf.material = "brick";
    BaseSpec base; base.height = 1.2; base.face = bf;
    TowerFace tf; tf.kind = FaceKind::punched; tf.wall = Rgb{0.34, 0.17, 0.13}; tf.glass = Rgb{0.2, 0.22, 0.24}; tf.pitch = 4.6; tf.floor = 6.4; tf.solid = 0.5; tf.head = "segmental"; tf.material = "brick";
    Tier t0; t0.to = 1; t0.face = tf;
    TierCornice tc; tc.depth = 0.7; tc.height = 0.8; t0.cornice = tc;
    Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = Rgb{0.3, 0.16, 0.12}; cr.material = "brick";
    TowerSpec spec; spec.height = H; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :200
    {  // :205
      const Ring ring = towerRing(fit);
      int best = 0;
      for (int i = 0; i < (int)ring.size(); i++) if (edgeAt(ring, i).L > edgeAt(ring, best).L) best = i;
      SignSpec ss; ss.type = "flat"; ss.text = "CABLE CAR MUSEUM"; ss.h = 0.9; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{0.95, 0.9, 0.78}; ss.panel = Rgb{0.12, 0.1, 0.09}; ss.lit = "front";  // :209
      SignPlace w; w.ring = ring; w.edge = best; w.y = 11.6; w.along = 0.5;
      sign(out, ss, w);
    }
    return true;
  }
  if (key == "warmingHut") {  // prominent.ts:215
    const double H = 5;  // :216
    Fit f = fit; f.height = H;  // :217
    TowerFace bf; bf.kind = FaceKind::blank; bf.wall = Rgb{0.5, 0.5, 0.48}; bf.material = "concrete";
    BaseSpec base; base.height = 0.6; base.face = bf;
    TowerFace tf; tf.kind = FaceKind::punched; tf.wall = Rgb{0.93, 0.92, 0.88}; tf.glass = Rgb{0.22, 0.26, 0.3}; tf.pitch = 2.8; tf.floor = 4.4; tf.solid = 0.45; tf.material = "clapboard";
    Tier t0; t0.to = 1; t0.face = tf;
    Crown cr; cr.kind = "hip"; cr.height = 1.6; cr.inset = -0.5; cr.colour = Rgb{0.46, 0.47, 0.48}; cr.material = "metal";
    TowerSpec spec; spec.height = H; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :217
    return true;
  }
  return false;
}

inline bool has(const std::string& key) {
  static const char* const KEYS[] = {"montgomeryGlassCube", "gearyTower", "pofaHall", "cruiseTerminal27", "cableCarBarn", "warmingHut", "stRegisTower", "holidayInnTower", "holidayInnPodium", "somaGrand", "isleHouse", "oneMissionBay", "symphonyTowers", "jfkTowers", "folsom230"};
  for (const char* k : KEYS) if (key == k) return true;
  return false;
}

}  // namespace sf_prominent_ts
}  // namespace geo
