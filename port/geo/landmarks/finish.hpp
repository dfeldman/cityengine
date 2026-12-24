// landmarks/finish.hpp — what the famous buildings are made of, where the builder gave only a colour and the colour alone does not say (shaders/landmark-surface.gdshaderinc
// reads a face's surface id first, then its colour). Each row: a colour the builder uses and the surface it is; lighter and darker mixes of the same colour count too.
// Applied after the build (godot/src/landmarks_port.cpp), so the builders stay as their TS originals. GP_NOFINISH=1 leaves it out.
#pragma once
#include <cmath>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <vector>
#include "../tune.hpp"
#include "kit.hpp"

namespace geo {

struct FinishRow { Rgb colour; const char* surface; double tint = 1; };   // tint: the colour itself lighter or darker, where the painted one was wrong; surface "": as the colour says
TUNE(double, FINISH_NEAR, 0.022); TUNE(double, FINISH_LO, 0.62); TUNE(double, FINISH_HI, 1.45); TUNE(double, FINISH_IRON, 1.02);   // how near a colour must be, and how much darker or lighter it may be mixed

inline const std::unordered_map<std::string, std::vector<FinishRow>>& finishTable() {
  static const std::unordered_map<std::string, std::vector<FinishRow>> T = {
    // Paris
    {"louvrePalace", {{hex("#2b323b"), "tile", 1.25}, {hex("#696e72"), "metal"}, {hex("#86aaa2"), "glass"}, {{0.74, 0.73, 0.69}, "clapboard"}}},
    {"louvrePyramid", {{{0.4, 0.48, 0.54}, "glass"}, {{0.28, 0.3, 0.32}, "metal"}, {{0.3, 0.31, 0.32}, "granite"}}},
    {"notreDameFull", {{hex("#7a838a"), "metal"}}},
    {"hotelDeVille", {{hex("#4e555d"), "tile"}}},
    {"palaisGarnier", {{hex("#7c8588"), "metal"}, {hex("#7fa78f"), "copper"}, {hex("#a5c2ad"), "copper"}, {hex("#5f8d7f"), "copper"}}},
    {"grandPalais", {{{0.3, 0.37, 0.39}, "glass"}, {{0.24, 0.39, 0.32}, "metal"}, {{0.27, 0.43, 0.36}, "copper"}}},
    {"sacreCoeurFull", {{{0.83, 0.82, 0.785}, "", 0.88}, {{0.85, 0.84, 0.81}, "", 0.9}, {{0.32, 0.43, 0.37}, "copper"}}},
    {"invalidesDome", {{hex("#333d3e"), "metal", 1.35}, {hex("#4e5659"), "tile"}}},
    {"pantheonFull", {{{0.56, 0.6, 0.61}, "metal"}}},
    {"pompidou", {{{0.46, 0.55, 0.62}, "glass", 0.62}, {{0.93, 0.93, 0.92}, "metal"}, {{0.78, 0.79, 0.8}, "metal"}, {{0.72, 0.8, 0.84}, "glass"}, {{0.78, 0.14, 0.1}, "metal"}}},
    {"eiffelTowerFull", {{{0.34, 0.27, 0.205}, "metal"}, {{0.27, 0.215, 0.165}, "metal"}}},
    {"leLargeMain", {{{0.175, 0.147, 0.132}, "metal"}}},
    {"superItalie", {{hex("#3a3a39"), "glass"}}},
    {"stMicroMontrouge", {{{0.24, 0.37, 0.53}, "glass"}, {{0.14, 0.21, 0.29}, "glass"}}},
    {"grandsMoulins", {{{0.15, 0.13, 0.12}, "metal"}}},
    {"palaisFemme", {{{0.80, 0.69, 0.48}, "brick"}}},
    // San Francisco
    {"oneMaritimePlaza", {{{0.16, 0.14, 0.12}, "metal"}}},
    {"cityHall", {{{0.82, 0.81, 0.78}, "", 0.86}, {{0.88, 0.87, 0.84}, "", 0.84}, {{0.5, 0.55, 0.62}, "metal", 0.8}, {{0.38, 0.42, 0.48}, "metal", 0.85}}},
    {"transamericaPyramid", {{{0.9, 0.89, 0.86}, "concrete"}, {{0.72, 0.71, 0.69}, "concrete"}, {{0.22, 0.25, 0.3}, "glass"}}},
    {"salesforceTower", {{{0.5, 0.62, 0.74}, "glass"}, {{0.62, 0.72, 0.8}, "glass"}, {{0.62, 0.68, 0.76}, "glass"}, {{0.86, 0.88, 0.9}, "metal"}, {{0.74, 0.8, 0.86}, "metal", 0.95}}},
    {"coitTower", {{{0.6, 0.6, 0.58}, "concrete"}, {{0.56, 0.53, 0.49}, "concrete"}}},
    {"palaceOfFineArts_3301_lyon", {{{0.80, 0.73, 0.60}, "stucco"}, {{0.74, 0.60, 0.52}, "stucco"}}},
    {"goldenGateBridgeNear", {{{0.755, 0.305, 0.225}, "metal"}, {{0.6, 0.235, 0.17}, "metal"}, {{0.8, 0.78, 0.72}, "concrete"}, {{0.6, 0.6, 0.58}, "concrete"}, {{0.66, 0.64, 0.6}, "concrete"}, {{0.58, 0.56, 0.52}, "concrete"}}},
    {"goldenGateBridge", {{{0.755, 0.305, 0.225}, "metal"}, {{0.6, 0.235, 0.17}, "metal"}, {{0.6, 0.6, 0.58}, "concrete"}}},
    {"bayBridgeNear", {{{0.7, 0.72, 0.74}, "metal"}, {{0.86, 0.86, 0.82}, "metal"}, {{0.74, 0.72, 0.68}, "concrete"}, {{0.46, 0.36, 0.28}, "metal"}}},
    {"bayBridge", {{{0.7, 0.72, 0.74}, "metal"}, {{0.74, 0.72, 0.68}, "concrete"}}},
    {"paintedLady", {{{0.93, 0.92, 0.88}, "stucco"}, {{0.3, 0.3, 0.31}, "tile"}}},   // (all seven)
  };
  return T;
}

// ---- by group: builders whose untagged faces the shader's guess gets wrong as a whole (tests/lm_audit.cpp lists them). The guess is right for limestone, so a builder not named here is taken as it is.
// What a group says holds for faces the shader would take for ashlar, for bare concrete or for a pane; roofs, gilding, slate, copper and ironwork stay with the guess.
struct FinishGroup { const char* wall; const char* cool; const char* pane; };   // pale upright faces · grey-blue ones · dark blue ones ("" = as guessed)
inline const std::unordered_map<std::string, FinishGroup>& finishGroups() {
  static const std::unordered_map<std::string, FinishGroup> G = [] {
    std::unordered_map<std::string, FinishGroup> g; const auto put = [&](FinishGroup f, std::initializer_list<const char*> names) { for (const char* n : names) g[n] = f; };
    // precast and cast concrete: slabs, towers, ministries, piers
    put({"concrete", "metal", ""}, {"orguesDeFlandre", "orguesBloc", "quatreTemps", "hexagoneBalard", "hotelMeridienEtoile", "tourTotem", "flandreModern", "flandreSlab", "dgac", "tourDGA", "tourBoucry", "tourBasalte", "capgemini", "damiersDauphine", "damiersBretagne",
      "damiersAnjou", "damiersChampagne", "citeMusique", "lesFrigos", "keiko", "passyKennedy", "malakoffSlab", "halleAuxFarines", "aubervilliersShed", "halleFreyssinet", "gareMontparnasse", "hennebique", "basiliqueSainteJeanneDArc", "fondationLouisVuitton", "citeDeLaMode",
      "parcDesPrinces", "parc55", "hiltonUnionSquare", "operaPlazaBlock", "municipalPier", "transbayBusRampBridge", "sutroParapet", "torpedoAssembly_YBI", "ucsfMissionBayHospital"});
    // render and stucco: music halls, the mosque, the Moderne
    put({"stucco", "", ""}, {"grandeMosquee", "moulinRouge", "cigale", "louxor", "grandRex", "bataclan", "casinoParis", "foliesBergere", "paquebot", "grandsMoulins", "galileoHigh", "santaRosa", "portalsOfThePast", "clarionAlley", "balmyAlley", "womensBuilding"});
    // glass towers and halls: the dark bands are coated glass, the pale ones their metal
    put({"metal", "metal", "glass"}, {"millenniumTower", "mosconeWest", "theLink", "cbx", "majunga", "bnfTower", "lumiereBercy", "boatWings", "tribunal", "franceTelevisions"});
    // painted or bare metal: masts, ships, sheds, enamelled panels
    put({"metal", "metal", ""}, {"maisonRadio", "sutroTowerNear", "sfBelle", "jeremiahOBrien", "eureka", "ferryGatesEFG", "citeDesSciences", "institutMondeArabe", "samaritaine"});
    // cut stone, though their manifest entries say stone: false (that kept the TypeScript game's printed courses off them; it left them smooth plaster here)
    put({"ashlar", "", ""}, {"placeVendome", "gabrielPalaces", "conciergerie", "grandHotel", "hotelBehague", "hotelBrienne", "hotelCastries", "hotelColbertTorcy", "hotelGaillard", "hotelGunsburg", "hotelLambert", "hotelLandolfoCarcano", "hotelMatignon", "hotelMercyArgenteau", "hotelMiramion",
      "hotelPaiva", "hotelPotocki", "hotelRohan", "hotelRoquelaure", "hotelSaintFlorentin", "hotelSoubise", "hotelVendome", "palaisChaillot", "palaisJusticeHarlay", "palaisJusticeMai", "placeVosges", "sciencesPoGuillaume", "sciencesPoSaintThomas", "cloudFronton", "cloudRond", "mobilierNational"});
    put({"clapboard", "", ""}, {"haskellHouse", "sausalitoHouseboatDocks"});
    return g;
  }();
  return G;
}
TUNE(double, FINISH_ROOF, 0.70); TUNE(double, FINISH_ROOF_SAT, 0.13);   // a level grey face duller than this is a roof's gravel or a deck, not cut stone
/** the material of an untagged face, where the shader's guess (landmark-surface.gdshaderinc lmLook, s == 0) would be wrong; "" = the guess stands */
inline const char* finishOf(const FinishGroup* g, double r, double gr, double b, double up, bool bricks = false, bool paint = false) {
  const double hi = std::max({r, gr, b}), lo = std::min({r, gr, b}), sat = (hi - lo) / std::max(hi, 0.01), L = 0.3 * r + 0.59 * gr + 0.11 * b, cool = b / std::max(r, 0.004), a = std::fabs(up);
  if (r > 0.6 && b < 0.45 * r && gr > 0.66 * r && gr < 0.86 * r) return "";   // gilding
  if (gr > 0.14 && gr < 0.55 && r > 0.5 * gr && r < 0.8 * gr && b < 0.66 * gr && sat > 0.38 && (a < 0.8 || gr < 0.24)) return "foliage";   // hedges, climbers, banks; the level ones are lawn (cartoon-material-static.gdshaderinc `turf`)
  if (up > 0.93 && L >= FINISH_ROOF && sat < 0.36 && g && std::string(g->wall) == "ashlar") return "ashlar";   // a cut stone house's ledges and terraces
  if (up > 0.93) return sat < FINISH_ROOF_SAT && L > 0.42 && L < FINISH_ROOF && cool < 1.03 ? "concrete" : "";
  if (a > 0.7) return "";
  if (cool > 1.03 && sat < 0.5 && gr > 0.92 * r) {
    if (L > 0.125 && (L < 0.34 || (cool > 1.10 && L < 0.62))) return g && a < 0.35 ? g->pane : "";
    if (gr > 1.12 * r && b > 0.82 * gr && b < 1.12 * gr && L > 0.3 && sat > 0.12 && !(g && *g->pane)) return "";   // patina on copper
    if (g && *g->cool) return g->cool;
    return L < 0.34 ? "" : cool > 1.12 && L < 0.9 && a < 0.35 ? "glass" : "metal";   // pale blue-grey is never bare concrete: coated glass, or a metal panel
  }
  if (g && std::string(g->wall) == "metal" && L > 0.12 && sat > 0.4) return "metal";   // the red of a mast, a ship's paint
  if (g && std::string(g->wall) == "ashlar" && sat < 0.50 && L > 0.45 && gr > 0.78 * r && r > b) return "ashlar";   // golden limestone
  if (bricks && r > 1.5 * b && gr < 0.74 * r && L > 0.2 && L < 0.6 && sat < 0.75) return "brick";   // the piers and narrow strips of a brick house: too small for the shader's guess
  if (paint && sat > 0.5 && L > 0.06 && !(r > gr && gr > 0.6 * r)) return g && std::string(g->wall) == "stucco" ? "stucco" : "metal";   // a strong colour is paint: on render where the house is rendered (murals), else on metal
  return g && sat < 0.36 && L > 0.42 ? g->wall : "";
}

inline void finishLandmark(const std::string& proc, MeshBuilder& mb) {
  static const bool off = std::getenv("GP_NOFINISH") != nullptr; if (off) return;
  static const std::vector<FinishRow> none; static const bool rowsOnly = std::getenv("GP_FINISHROWS") != nullptr;   // (as it was before the groups, to compare)
  const auto it = finishTable().find(proc.rfind("paintedLady", 0) == 0 ? "paintedLady" : proc); const std::vector<FinishRow>& rows = it == finishTable().end() ? none : it->second;
  const auto gi = finishGroups().find(proc); const FinishGroup* group = gi == finishGroups().end() ? nullptr : &gi->second;
  const bool louvre = proc.rfind("louvre", 0) == 0, civic = proc == "parisCivic"; long nb = 0; for (size_t i = 3; i < mb.colors.size(); i += 4) nb += std::fabs(mb.colors[i] - surfaceTag("brick")) < 1e-9; const bool bricks = !louvre && nb > 40;
  for (size_t i = 0; i + 3 < mb.colors.size(); i += 4) {
    if (civic && mb.colors[i + 3] == 0) {   // the set-back attic on a school's or a ministry's roof: its slate-grey sides were taken for panes; its flat roof is gravel
      const double r = mb.colors[i], g = mb.colors[i + 1], b = mb.colors[i + 2], L = 0.3 * r + 0.59 * g + 0.11 * b, hi = std::max({r, g, b}), sat = (hi - std::min({r, g, b})) / std::max(hi, 0.01), up = mb.normals[i / 4 * 3 + 1];
      if (std::fabs(up) < 0.35 && L > 0.24 && L < 0.46 && sat < 0.25) { mb.colors[i + 3] = surfaceTag("tile"); continue; } if (up > 0.93 && L > 0.42 && L < 0.56 && sat < 0.32) { mb.colors[i + 3] = surfaceTag("concrete"); continue; }
    }
    if (proc == "hotelDeCluny" && std::fabs(mb.colors[i + 3] - surfaceTag("rock")) < 1e-9) mb.colors[i + 3] = surfaceTag("ashlar");   // its old walls are courses of small stones, not rock
    if (proc == "hotelDeCluny" && mb.colors[i + 3] == 0 && std::fabs(mb.colors[i] - 0.231) < 0.02 && std::fabs(mb.colors[i + 2] - 0.122) < 0.02) mb.colors[i + 3] = surfaceTag("planks");   // its doors
    if (mb.colors[i + 3] != 0) continue;   // tagged by the builder, or a light
    const double r = mb.colors[i], g = mb.colors[i + 1], b = mb.colors[i + 2]; const FinishRow* best = nullptr; double near = FINISH_NEAR;
    for (const FinishRow& f : rows) {
      const double k = (r + g + b) / (f.colour[0] + f.colour[1] + f.colour[2]); if (k < FINISH_LO || k > FINISH_HI) continue;
      const double d = std::max({std::fabs(r - k * f.colour[0]), std::fabs(g - k * f.colour[1]), std::fabs(b - k * f.colour[2])}) + 0.02 * std::fabs(k - 1); if (d < near) { near = d; best = &f; }
    }
    if (!best) { if (!rowsOnly) { const char* f = finishOf(group, r, g, b, mb.normals[i / 4 * 3 + 1], bricks, !louvre); if (*f) mb.colors[i + 3] = surfaceTag(f); } continue; }
    mb.colors[i + 3] = surfaceTag(best->surface); if (best->tint != 1) for (int k = 0; k < 3; k++) mb.colors[i + k] = std::min(1.0, mb.colors[i + k] * best->tint);
  }
}

/** how worn a building is, in the surface id's fraction: +0.3 of a step old, -0.3 new, nothing as most (shaders/cartoon-material-static.gdshaderinc vSurface, lmWear). Last of all, after reliefLandmark: the ids are compared exactly before.
 *  A new wall whose material is only guessed (id 0) cannot say so. */
TUNE(double, FINISH_WEAR, 0.3);
inline void finishWear(const std::string& proc, MeshBuilder& mb) {
  static const std::unordered_map<std::string, int> W = [] { std::unordered_map<std::string, int> w; const auto put = [&](int k, std::initializer_list<const char*> names) { for (const char* n : names) w[n] = k; };
    put(1, {"notreDameFull", "conciergerie", "hotelDeCluny", "saintGervais", "saintMerri", "saintPaul", "sainteChapelle", "tourSaintJacques", "hotelDeSens", "saintDenysPortico", "flamelHouse", "placeVosges", "hotelLambert", "saintSulpice", "carmesChurch", "saintMedard", "saintPierreMontmartre", "collegeDesBernardins", "chapelleVincennes",
            "valDeGrace", "salpetriere", "chapelleSalpetriere", "menagerieHouse", "bateauLavoir", "arenesWestWall", "lesFrigos", "sutroParapet", "municipalPier", "torpedoAssembly_YBI", "portalsOfThePast", "coitTower", "graceCathedral", "pier31", "pier48", "pier26", "fortMasonBlock", "orguesDeFlandre", "orguesBloc", "moulinRouge"});
    put(-1, {"operaBastille", "fondationLouisVuitton", "louvrePyramid", "louvreInverted", "millenniumTower", "salesforceTower", "mosconeWest", "fremont181", "parc55", "bnfTower", "institutMondeArabe", "tribunal", "daviesWard", "visaMissionRock", "fourFiftySixMontgomery", "curialTower", "mobilierNational", "oneOhOneCalifornia", "fiveFiveFiveCalifornia"});
    return w; }();
  const auto it = W.find(proc); if (it == W.end()) return; for (size_t i = 3; i < mb.colors.size(); i += 4) { double& a = mb.colors[i]; if (a >= 0.38 || (it->second < 0 && a < 1e-6)) continue; a += it->second * FINISH_WEAR / 64.0; }
}

/** a bridge has no windows: its cool dark faces are painted iron, not glass (the shader would take an upright one for a pane) */
inline void finishBridge(MeshBuilder& mb) {
  static const bool off = std::getenv("GP_NOFINISH") != nullptr; if (off) return;
  for (size_t i = 0; i + 3 < mb.colors.size(); i += 4) {
    const double r = mb.colors[i], g = mb.colors[i + 1], b = mb.colors[i + 2];
    if (mb.colors[i + 3] == 0 && b > r * FINISH_IRON && 0.3 * r + 0.59 * g + 0.11 * b < 0.62) mb.colors[i + 3] = surfaceTag("metal");
  }
}

}  // namespace geo
