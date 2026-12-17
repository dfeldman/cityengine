// landmarks/sf/civic-6.ts — rows said with the tower kit alone (one tower() call each). Line-by-line; `// civic-6.ts:N` tags.
#pragma once
#include <optional>
#include <string>
#include "tower.hpp"

namespace geo {
namespace sf_civic_6_ts {

// Builds one row by its key; false when the key is not one of the rows here.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "flexdrive")
  // civic-6.ts:12 flexdrive
  {
    Fit f = fit; f.height = 14;  // :13
    TowerFace bf; bf.kind = FaceKind::punched; bf.wall = Rgb{0.14, 0.14, 0.15}; bf.glass = Rgb{0.16, 0.2, 0.22}; bf.pitch = 4.2; bf.floor = 4.4; bf.solid = 0.4; bf.material = "concrete";
    BaseSpec base; base.height = 4.4; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.88, 0.88, 0.86}; tf0.glass = Rgb{0.16, 0.2, 0.24}; tf0.pitch = 4.2; tf0.floor = 4.2; tf0.solid = 0.45; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.8; cr.colour = Rgb{0.86, 0.86, 0.84}; cr.material = "concrete";
    TowerSpec spec; spec.height = 14; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :14
    return true;
  }
  if (key == "multiServiceCenterSouth")
  // civic-6.ts:25 multiServiceCenterSouth
  {
    Fit f = fit; f.height = 11;  // :26
    TowerFace bf; bf.kind = FaceKind::punched; bf.wall = Rgb{0.16, 0.24, 0.52}; bf.glass = Rgb{0.18, 0.2, 0.24}; bf.pitch = 4; bf.floor = 3.6; bf.solid = 0.7; bf.material = "stucco";
    BaseSpec base; base.height = 3.6; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.42, 0.54, 0.76}; tf0.glass = Rgb{0.26, 0.3, 0.36}; tf0.pitch = 3.6; tf0.floor = 3.4; tf0.solid = 0.5; tf0.material = "stucco"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.9; cr.colour = Rgb{0.62, 0.16, 0.16}; cr.material = "metal";
    TowerSpec spec; spec.height = 11; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :27
    return true;
  }
  if (key == "tenderloinRecreationCenter")
  // civic-6.ts:39 tenderloinRecreationCenter
  {
    Fit f = fit; f.height = 10;  // :40
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::bays; tf0.wall = Rgb{0.48, 0.32, 0.26}; tf0.glass = Rgb{0.28, 0.32, 0.38}; tf0.pitch = 3.2; tf0.floor = 3.5; tf0.material = "brick"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.7; cr.colour = Rgb{0.42, 0.28, 0.22}; cr.material = "brick";
    TowerSpec spec; spec.height = 10; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :41
    return true;
  }
  if (key == "northernPoliceStation")
  // civic-6.ts:50 northernPoliceStation
  {
    Fit f = fit; f.height = 7;  // :51
    TowerFace bf; bf.kind = FaceKind::punched; bf.wall = Rgb{0.5, 0.56, 0.6}; bf.glass = Rgb{0.2, 0.26, 0.3}; bf.pitch = 4.5; bf.floor = 3; bf.solid = 0.7; bf.material = "concrete";
    BaseSpec base; base.height = 3; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::blank; tf0.wall = Rgb{0.62, 0.62, 0.62}; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.6; cr.colour = Rgb{0.2, 0.36, 0.62}; cr.material = "metal";
    TowerSpec spec; spec.height = 7; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :52
    return true;
  }
  if (key == "californiaHighwayPatrol")
  // civic-6.ts:63 californiaHighwayPatrol
  {
    Fit f = fit; f.height = 6;  // :64
    TowerFace bf; bf.kind = FaceKind::punched; bf.wall = Rgb{0.44, 0.3, 0.26}; bf.glass = Rgb{0.2, 0.24, 0.28}; bf.pitch = 2.8; bf.floor = 2.5; bf.solid = 0.5; bf.material = "brick";
    BaseSpec base; base.height = 2.5; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.88, 0.86, 0.82}; tf0.glass = Rgb{0.3, 0.36, 0.42}; tf0.pitch = 3; tf0.floor = 3; tf0.solid = 0.4; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.5; cr.colour = Rgb{0.8, 0.78, 0.74}; cr.material = "concrete";
    TowerSpec spec; spec.height = 6; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :65
    return true;
  }
  if (key == "crissyFieldCenter")
  // civic-6.ts:76 crissyFieldCenter
  {
    Fit f = fit; f.height = 5;  // :77
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.86, 0.84, 0.78}; tf0.glass = Rgb{0.3, 0.36, 0.42}; tf0.pitch = 3; tf0.floor = 4.5; tf0.solid = 0.5; tf0.material = "stucco"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.5; cr.colour = Rgb{0.6, 0.56, 0.5}; cr.material = "concrete";
    TowerSpec spec; spec.height = 5; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :78
    return true;
  }
  if (key == "westernAdditionBranchLibrary")
  // civic-6.ts:87 westernAdditionBranchLibrary
  {
    Fit f = fit; f.height = 4.5;  // :88
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.9, 0.9, 0.88}; tf0.glass = Rgb{0.3, 0.36, 0.4}; tf0.pitch = 3.6; tf0.floor = 4.5; tf0.solid = 0.45; tf0.material = "concrete"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.6; cr.colour = Rgb{0.6, 0.62, 0.64}; cr.material = "metal";
    TowerSpec spec; spec.height = 4.5; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :89
    return true;
  }
  if (key == "pacificHeightsSchool")
  // civic-6.ts:100 pacificHeightsSchool
  {
    Fit f = fit; f.height = 14;  // :101
    TowerFace bf; bf.kind = FaceKind::punched; bf.wall = Rgb{0.86, 0.84, 0.78}; bf.glass = Rgb{0.28, 0.32, 0.36}; bf.pitch = 3.4; bf.floor = 4; bf.solid = 0.45; bf.material = "ashlar";
    BaseSpec base; base.height = 4; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.88, 0.86, 0.8}; tf0.glass = Rgb{0.32, 0.38, 0.44}; tf0.pitch = 3.2; tf0.floor = 3.6; tf0.solid = 0.48; tf0.head = "pediment"; tf0.material = "ashlar"; t0.face = tf0;
    TierCornice tc0; tc0.depth = 1.2; tc0.height = 1; t0.cornice = tc0;
    Crown cr; cr.kind = "parapet"; cr.height = 1; cr.colour = Rgb{0.84, 0.82, 0.76}; cr.material = "ashlar";
    TowerSpec spec; spec.height = 14; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :102
    return true;
  }
  if (key == "unitedPlayaz")
  // civic-6.ts:112 unitedPlayaz
  {
    Fit f = fit; f.height = 18;  // :113
    TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.3, 0.28, 0.26}; bf.glass = Rgb{0.2, 0.22, 0.24}; bf.pitch = 3.2; bf.floor = 4;
    BaseSpec base; base.height = 4; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::bays; tf0.wall = Rgb{0.9, 0.86, 0.76}; tf0.glass = Rgb{0.34, 0.4, 0.44}; tf0.pitch = 4.2; tf0.floor = 3.2; tf0.solid = 0.4; tf0.material = "stucco"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.8; cr.colour = Rgb{0.88, 0.84, 0.74}; cr.material = "stucco";
    TowerSpec spec; spec.height = 18; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :114
    return true;
  }
  if (key == "sanFranciscoFireStation1")
  // civic-6.ts:126 sanFranciscoFireStation1
  {
    Fit f = fit; f.height = 14;  // :127
    TowerFace bf; bf.kind = FaceKind::punched; bf.wall = Rgb{0.24, 0.24, 0.26}; bf.glass = Rgb{0.62, 0.14, 0.12}; bf.pitch = 5.5; bf.floor = 5; bf.solid = 0.35; bf.material = "metal";
    BaseSpec base; base.height = 5; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.28, 0.28, 0.3}; tf0.glass = Rgb{0.24, 0.3, 0.34}; tf0.pitch = 4.6; tf0.floor = 3; tf0.solid = 0.78; tf0.material = "metal"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 0.7; cr.colour = Rgb{0.24, 0.24, 0.26}; cr.material = "metal";
    TowerSpec spec; spec.height = 14; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :128
    return true;
  }
  if (key == "townSchoolForBoys")
  // civic-6.ts:140 townSchoolForBoys
  {
    Fit f = fit; f.height = 16;  // :141
    TowerFace bf; bf.kind = FaceKind::punched; bf.wall = Rgb{0.52, 0.46, 0.38}; bf.glass = Rgb{0.24, 0.28, 0.32}; bf.pitch = 3.4; bf.floor = 3.5; bf.solid = 0.5; bf.material = "ashlar";
    BaseSpec base; base.height = 3.5; base.face = bf;
    Tier t0; t0.to = 1;
    TowerFace tf0; tf0.kind = FaceKind::punched; tf0.wall = Rgb{0.84, 0.76, 0.6}; tf0.glass = Rgb{0.3, 0.38, 0.44}; tf0.pitch = 3.6; tf0.floor = 3.6; tf0.solid = 0.45; tf0.material = "stucco"; t0.face = tf0;
    Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = Rgb{0.6, 0.72, 0.76}; cr.material = "glass";
    TowerSpec spec; spec.height = 16; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
    tower(out, f, spec);  // :142
    return true;
  }
  return false;
}

inline bool has(const std::string& key) {
  static const char* const KEYS[] = {"flexdrive", "multiServiceCenterSouth", "tenderloinRecreationCenter", "northernPoliceStation", "californiaHighwayPatrol", "crissyFieldCenter", "westernAdditionBranchLibrary", "pacificHeightsSchool", "unitedPlayaz", "sanFranciscoFireStation1", "townSchoolForBoys"};
  for (const char* k : KEYS) if (key == k) return true;
  return false;
}

}  // namespace sf_civic_6_ts
}  // namespace geo
