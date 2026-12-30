#include <unordered_map>
#include "landmarks_port.h"
#include "painted_water.hpp"
#include "apart.hpp"
#include "gallery_near.hpp"
#include "harbour.hpp"
#include "landmarks/finish.hpp"
#include "landmarks/fountain_dress.hpp"
#include "landmarks/relief.hpp"
#include "landmark_sides.hpp"
#include "landmarks/paris_colonne_vendome.hpp"
#include "landmarks/paris_flamel_house.hpp"
#include "landmarks/paris_batch8_highrises.hpp"
#include "landmarks/paris_batch3_towers.hpp"
#include "landmarks/paris_lmq21.hpp"
#include "landmarks/paris_lma22.hpp"
#include "landmarks/paris_lmg22.hpp"
#include "landmarks/paris_lmr21.hpp"
#include "landmarks/lmpc.hpp"
#include "landmarks/paris_lmt3.hpp"
#include "landmarks/paris_lmt4.hpp"
#include "landmarks/paris_lmt6.hpp"
#include "landmarks/paris_lmt14.hpp"
#include "landmarks/paris_lmt15.hpp"
#include "landmarks/sf_lmt17.hpp"
#include "landmarks/sf_lmf5.hpp"
#include "landmarks/paris_lmf5_wall_fountain.hpp"
#include "landmarks/paris_lmt8.hpp"
#include "landmarks/paris_lmt12.hpp"
#include "landmarks/paris_lmt12b.hpp"
#include "landmarks/paris_lmt18.hpp"
#include "landmarks/paris_lmt19.hpp"
#include "landmarks/paris_lmt25.hpp"
#include "landmarks/paris_lmt28.hpp"
#include "landmarks/paris_lmt29.hpp"
#include "landmarks/paris_lmt30.hpp"
#include "landmarks/paris_lmt31.hpp"
#include "landmarks/paris_lmf4.hpp"
#include "landmarks/paris_lmf6.hpp"
#include "landmarks/paris_lmf11.hpp"
#include "landmarks/sf_lmt27.hpp"
#include "landmarks/sf_lmt2.hpp"
#include "landmarks/sf_lmt9.hpp"
#include "landmarks/sf_lmt5.hpp"
#include "landmarks/sf_lmt1.hpp"
#include "landmarks/sf_lmsc_windmills.hpp"
#include "landmarks/sf_lmt10.hpp"
#include "landmarks/sf_lmt16.hpp"
#include "landmarks/sf_lmt22.hpp"
#include "landmarks/sf_showpieces_b.hpp"
#include "landmarks/sf_showpieces_c.hpp"
#include "landmarks/paris_lmt32.hpp"
#include "landmarks/sf_showpieces_a.hpp"
#include "landmarks/sf_lmt23.hpp"
#include "landmarks/paris_batch12_buildings.hpp"
#include "landmarks/paris_batch11_buildings.hpp"
#include "landmarks/paris_batch9_photo_towers.hpp"
#include "landmarks/paris_batch9_towers.hpp"
#include "landmarks/paris_fetes.hpp"
#include "landmarks/paris_batch10_towers.hpp"
#include "landmarks/paris_tour_saint_jacques.hpp"
#include "landmarks/placement.hpp"
#include "landmarks/sf_lyon_steps.hpp"
#include "landmarks/sf_coit_tower.hpp"
#include "landmarks/sf_golden_hydrant.hpp"
#include "landmarks/paris_louvre_pyramid.hpp"
#include "landmarks/paris_louvre_palace.hpp"
#include "landmarks/paris_louvre_rich.hpp"
#include "landmarks/paris_palais_chaillot.hpp"
#include "landmarks/paris_colonne_de_juillet.hpp"
#include "landmarks/paris_institut_dome.hpp"
#include "landmarks/sf_salesforce_tower.hpp"
#include "landmarks/sf_transamerica.hpp"
#include "landmarks/paris_pompidou.hpp"
#include "landmarks/paris_hotel_de_ville.hpp"
#include "landmarks/paris_temple_front.hpp"
#include "landmarks/sf_ferry_building.hpp"
#include "landmarks/paris_eiffel_tower_full.hpp"
#include "landmarks/paris_far_montparnasse.hpp"
#include "landmarks/paris_far_notre_dame.hpp"
#include "landmarks/paris_far_pantheon.hpp"
#include "landmarks/paris_far_sacre_coeur.hpp"
#include "landmarks/sf_sutro_tower.hpp"
#include "landmarks/paris_sainte_chapelle.hpp"
#include "landmarks/paris_institut_wings.hpp"
#include "landmarks/paris_grande_arche.hpp"
#include "landmarks/paris_areva.hpp"
#include "landmarks/paris_decouverte.hpp"
#include "landmarks/paris_halle_freyssinet.hpp"
#include "landmarks/paris_champs_elysees_theatre.hpp"
#include "landmarks/paris_hotel_sale.hpp"
#include "landmarks/paris_porte_doree.hpp"
#include "landmarks/paris_hotel_toulouse.hpp"
#include "landmarks/paris_bon_marche.hpp"
#include "landmarks/paris_lutetia.hpp"
#include "landmarks/paris_medicis_fountain.hpp"
#include "landmarks/paris_palais_femme.hpp"
#include "landmarks/paris_bataclan.hpp"
#include "landmarks/paris_palaces_cafes.hpp"
#include "landmarks/paris_bercy.hpp"
#include "landmarks/paris_grand_rex.hpp"
#include "landmarks/paris_galliera.hpp"
#include "landmarks/paris_alma.hpp"
#include "landmarks/paris_canopee.hpp"
#include "landmarks/paris_templeAmitie.hpp"
#include "landmarks/paris_villette.hpp"
#include "landmarks/paris_worship_a.hpp"
#include "landmarks/paris_worship_b.hpp"
#include "landmarks/paris_worship_c.hpp"
#include "landmarks/paris_worship_d.hpp"
#include "landmarks/paris_worship_h.hpp"
#include "landmarks/paris_worship_i.hpp"
#include "landmarks/paris_worship_j.hpp"
#include "landmarks/paris_worship_k.hpp"
#include "landmarks/paris_worship_l.hpp"
#include "landmarks/paris_worship_m.hpp"
#include "landmarks/paris_worship_n.hpp"
#include "landmarks/paris_worship_o.hpp"
#include "landmarks/paris_immeubleTheosophique.hpp"
#include "landmarks/paris_palais_royal.hpp"
#include "landmarks/paris_bourbon_courts.hpp"
#include "landmarks/paris_maison_radio.hpp"
#include "landmarks/paris_luxembourg_museum.hpp"
#include "landmarks/paris_louxor.hpp"
#include "landmarks/paris_folies_bergere.hpp"
#include "landmarks/paris_bhv.hpp"
#include "landmarks/paris_hotelFauchon.hpp"
#include "landmarks/paris_felixPotin.hpp"
#include "landmarks/paris_stHonore368.hpp"
#include "landmarks/paris_stHonore352.hpp"
#include "landmarks/paris_palaisBerlitz.hpp"
#include "landmarks/paris_hennebique.hpp"
#include "landmarks/paris_cercleNationalArmees.hpp"
#include "landmarks/paris_liszt3.hpp"
#include "landmarks/paris_creditLyonnais.hpp"
#include "landmarks/paris_liszt7.hpp"
#include "landmarks/paris_paquebot.hpp"
#include "landmarks/paris_homeHamonicMasson.hpp"
#include "landmarks/paris_plazaAthenee.hpp"
#include "landmarks/paris_lesueurOperaBlock.hpp"
#include "landmarks/paris_carreau_temple.hpp"
#include "landmarks/paris_cour_comptes.hpp"
#include "landmarks/paris_malesherbes5.hpp"
#include "landmarks/paris_lePigalle.hpp"
#include "landmarks/paris_poste_louvre.hpp"
#include "landmarks/paris_elysee.hpp"
#include "landmarks/paris_stMicroMontrouge.hpp"
#include "landmarks/paris_lumiereBercy.hpp"
#include "landmarks/paris_passyKennedy.hpp"
#include "landmarks/paris_tribunal_commerce.hpp"
#include "landmarks/paris_franceTelevisions.hpp"
#include "landmarks/paris_tourDGA.hpp"
#include "landmarks/paris_tourLaSabliere.hpp"
#include "landmarks/paris_grands_moulins.hpp"
#include "landmarks/paris_orangeBridge.hpp"
#include "landmarks/paris_bourse_travail.hpp"
#include "landmarks/paris_rochechouart.hpp"
#include "landmarks/paris_hyattEtoile.hpp"
#include "landmarks/paris_creditMutuelBerthier.hpp"
#include "landmarks/paris_weworkFrance.hpp"
#include "landmarks/paris_keiko.hpp"
#include "landmarks/paris_nuages_kit.hpp"
#include "landmarks/paris_opera_comique.hpp"
#include "landmarks/paris_cigale.hpp"
#include "landmarks/paris_olympia.hpp"
#include "landmarks/paris_chatelet.hpp"
#include "landmarks/paris_hotel_monnaie.hpp"
#include "landmarks/paris_tour_eria.hpp"
#include "landmarks/paris_la_pacific.hpp"
#include "landmarks/paris_observatoire.hpp"
#include "landmarks/paris_egalite.hpp"
#include "landmarks/paris_tour_franklin.hpp"
#include "landmarks/paris_tour_emblem.hpp"
#include "landmarks/paris_observatoire_fountain.hpp"
#include "landmarks/paris_lapin_agile.hpp"
#include "landmarks/paris_tour_basalte.hpp"
#include "landmarks/paris_societe_generale.hpp"
#include "landmarks/paris_les_gemeaux.hpp"
#include "landmarks/paris_legion_honneur.hpp"
#include "landmarks/paris_campusea.hpp"
#include "landmarks/paris_tour_voltaire.hpp"
#include "landmarks/paris_tour_sequoia.hpp"
#include "landmarks/paris_brongniart.hpp"
#include "landmarks/paris_espace21.hpp"
#include "landmarks/paris_quartier_audran_b.hpp"
#include "landmarks/paris_quartier_audran_a.hpp"
#include "landmarks/paris_drouot.hpp"
#include "landmarks/paris_le_colisee.hpp"
#include "landmarks/paris_apollonia.hpp"
#include "landmarks/paris_residence_louis_pouey.hpp"
#include "landmarks/paris_tokyoParvis.hpp"
#include "landmarks/paris_odeon.hpp"
#include "landmarks/paris_marche_saint_germain.hpp"
#include "landmarks/paris_iena.hpp"
#include "landmarks/paris_hotel_beauvau.hpp"
#include "landmarks/paris_le_pacifique.hpp"
#include "landmarks/paris_tour_idemia.hpp"
#include "landmarks/paris_tour_pascal_b.hpp"
#include "landmarks/paris_tour_pascal_a.hpp"
#include "landmarks/paris_hotel_renaissance.hpp"
#include "landmarks/paris_residence_vision80.hpp"
#include "landmarks/paris_tour_enedis.hpp"
#include "landmarks/paris_residence_marechal_leclerc.hpp"
#include "landmarks/paris_residence_les_dauphins.hpp"
#include "landmarks/paris_kupka_c.hpp"
#include "landmarks/paris_kupka_ab.hpp"
#include "landmarks/paris_defense_plaza.hpp"
#include "landmarks/paris_batch5_parks.hpp"
#include "landmarks/sf_recipe_rows.hpp"
#include "landmarks/sf_facade_rows.hpp"
#include "landmarks/tower_rows.hpp"
#include "landmarks/sf_piers.hpp"
#include "landmarks/sf_batch_1006.hpp"
#include "landmarks/sf_painted_ladies.hpp"
#include "landmarks/sf_church.hpp"
#include "landmarks/sf_market_fidi_rest.hpp"
#include "landmarks/sf_pier39.hpp"
#include "landmarks/sf_wharf_shops.hpp"
#include "landmarks/shop_glass.hpp"
#include "landmarks/sf_wharf_carnival.hpp"
#include "landmarks/sf_wharf_landside.hpp"
#include "landmarks/sf_small_b4.hpp"
#include "landmarks/sf_towers_extra.hpp"
#include "landmarks/sf_foundry_ag.hpp"
#include "landmarks/sf_prominent.hpp"
#include "landmarks/sf_harrison_wf_rows.hpp"
#include "landmarks/sf_market_upper_rows.hpp"
#include "landmarks/sf_market_west_rows.hpp"
#include "landmarks/sf_embarcadero_south_rows.hpp"
#include "landmarks/sf_hospitals_rows.hpp"
#include "landmarks/sf_union_square_rows.hpp"
#include "landmarks/sf_union_square.hpp"
#include "landmarks/sf_s21.hpp"
#include "landmarks/sf_market_east.hpp"
#include "landmarks/sf_pier39_style.hpp"
#include "landmarks/sf_downtown_t4.hpp"
#include "landmarks/sf_churches_5.hpp"
#include "landmarks/sf_civic_6.hpp"
#include "landmarks/sf_kit_churches.hpp"
#include "landmarks/sf_ring_tower.hpp"
#include "landmarks/sf_speaker_towers.hpp"
#include "landmarks/sf_bart_plazas.hpp"
#include "landmarks/sf_classical_column.hpp"
#include "landmarks/sf_flower_gardens.hpp"
#include "landmarks/sf_b6.hpp"
#include "landmarks/sf_lmt13.hpp"
#include "landmarks/sf_lmt20.hpp"
#include "landmarks/sf_lmt21.hpp"
#include "landmarks/sf_s21.hpp"
#include "landmarks/paris_lmt7.hpp"
#include "landmarks/paris_trianon.hpp"
#include "landmarks/paris_audit_evolution.hpp"
#include "landmarks/paris_versailles_road.hpp"
#include "landmarks/paris_templeTeoChew.hpp"
#include "landmarks/paris_templeAmour.hpp"
#include "landmarks/paris_centreEuropeenJudaisme.hpp"
#include "landmarks/paris_centreCulturelMusulman.hpp"
#include "landmarks/paris_synagogueLevallois.hpp"
#include "landmarks/paris_bourbonGate.hpp"
#include "landmarks/paris_hotelGrandOrient.hpp"
#include "landmarks/paris_synagogueNazareth.hpp"
#include "landmarks/paris_audit_ministere_culture.hpp"
#include "landmarks/paris_pagodeAsiatiqueRouge.hpp"
#include "landmarks/paris_audit_landscape.hpp"
#include "landmarks/paris_audit_champs_pavilions.hpp"
#include "landmarks/paris_egliseSaintPierre.hpp"
#include "landmarks/paris_audit_iron_halls.hpp"
#include "landmarks/paris_egliseSaintMarcel.hpp"
#include "landmarks/paris_audit_refuge.hpp"
#include "landmarks/paris_porcelainerie_clignancourt.hpp"
#include "landmarks/paris_audit_towers.hpp"
#include "landmarks/paris_egliseTrinite.hpp"
#include "landmarks/paris_batch2_unesco_enclosure.hpp"
#include "landmarks/paris_egliseSuedoise.hpp"
#include "landmarks/paris_batch7_defense.hpp"
#include "landmarks/paris_egliseDanoise.hpp"
#include "landmarks/paris_egliseBonSecours.hpp"
#include "landmarks/paris_batch6_fronts.hpp"
#include "landmarks/paris_batch4_hotels.hpp"
#include "landmarks/paris_montsud_atlantique.hpp"
#include "landmarks/paris_canal_saint_martin.hpp"
#include "landmarks/paris_venues_gardens.hpp"
#include "landmarks/paris_bugs_artworks.hpp"
#include "landmarks/paris_egliseBillettes.hpp"
#include "landmarks/paris_templeRencontre.hpp"
#include "landmarks/paris_batch6_passages.hpp"
#include "landmarks/paris_batch6_arenes_wall.hpp"
#include "landmarks/paris_batch6_cite.hpp"
#include "landmarks/paris_memorial_lechevallier.hpp"
#include "landmarks/paris_memorial_jaures.hpp"
#include "landmarks/paris_versailles_neptune.hpp"
#include "landmarks/paris_versailles_fontaine_saint_louis.hpp"
#include "landmarks/paris_versailles_parterre_basins.hpp"
#include "landmarks/paris_versailles_communs.hpp"
#include "landmarks/paris_versailles_trianon_garden.hpp"
#include "landmarks/paris_versailles_bosquets.hpp"
#include "landmarks/paris_batch6_parks.hpp"
#include "landmarks/paris_batch2_parks.hpp"
#include "landmarks/paris_defense_abstract_west.hpp"
#include "landmarks/paris_defense_abstract_east.hpp"
#include "landmarks/paris_defense_figurative_east.hpp"
#include "landmarks/paris_versailles_fontaine_quatre_paves.hpp"
#include "landmarks/paris_memorial_jaz.hpp"
#include "landmarks/paris_memorial_perronet.hpp"
#include "landmarks/paris_memorial_karavan.hpp"
#include "landmarks/paris_batch3_malls.hpp"
#include "landmarks/paris_memorial_gaulle_courbevoie.hpp"
#include "landmarks/paris_memorial_martyrs.hpp"
#include "landmarks/paris_memorial_gaulle_puteaux.hpp"
#include "landmarks/paris_templeSaintPaulMontmartre.hpp"
#include "landmarks/paris_batch7_institutes.hpp"
#include "landmarks/paris_memorial_chaise.hpp"
#include "landmarks/paris_memorial_totem.hpp"
#include "landmarks/paris_templePlaisance.hpp"
#include "landmarks/paris_templePetiteEtoile.hpp"
#include "landmarks/paris_versailles_colonnade.hpp"
#include "landmarks/paris_the_link.hpp"
#include "landmarks/paris_trinity.hpp"
#include "landmarks/paris_templeNeuilly.hpp"
#include "landmarks/paris_templeFoyerAme.hpp"
#include "landmarks/paris_templeLuxembourg.hpp"
#include "landmarks/paris_batch1_cartier.hpp"
#include "landmarks/paris_batch1_hospitals.hpp"
#include "landmarks/paris_saint_gobain.hpp"
#include "landmarks/paris_majunga.hpp"
#include "landmarks/paris_batch3_parks.hpp"
#include "landmarks/paris_hekla.hpp"
#include "landmarks/paris_granite.hpp"
#include "landmarks/paris_carpe_diem.hpp"
#include "landmarks/paris_batch1_parks.hpp"
#include "landmarks/paris_tour_coupole.hpp"
#include "landmarks/paris_tour_alto.hpp"
#include "landmarks/paris_templeBatignolles.hpp"
#include "landmarks/paris_templeBelleville.hpp"
#include "landmarks/paris_batch1_parks.hpp"
#include "landmarks/paris_tour_first.hpp"
#include "landmarks/paris_temple_annonciation.hpp"
#include "landmarks/paris_temple_pentemont.hpp"
#include "landmarks/paris_temple_redemption.hpp"
#include "landmarks/paris_temple_saint_esprit.hpp"
#include "landmarks/paris_temple_etoile.hpp"
#include "landmarks/paris_coeur_defense.hpp"
#include "landmarks/paris_engie_t1.hpp"
#include "landmarks/paris_cb21.hpp"
#include "landmarks/paris_avray_eglise.hpp"
#include "landmarks/paris_tour_d2.hpp"
#include "landmarks/paris_austerlitz_cap.hpp"
#include "landmarks/paris_terre_plein.hpp"
#include "landmarks/paris_saint_sulpice.hpp"
#include "landmarks/paris_oratoire_du_louvre.hpp"
#include "landmarks/paris_eglise_americaine.hpp"
#include "landmarks/paris_baptiste_lille.hpp"
#include "landmarks/paris_christuskirche.hpp"
#include "landmarks/paris_eglise_bethanie.hpp"
#include "landmarks/paris_eglise_ascension.hpp"
#include "landmarks/paris_eglise_adventiste_bineau.hpp"
#include "landmarks/paris_conciergerie.hpp"
#include "landmarks/paris_bourse_commerce.hpp"
#include "landmarks/paris_luxembourg.hpp"
#include "landmarks/paris_pantheon.hpp"
#include "landmarks/paris_petit_palais.hpp"
#include "landmarks/paris_gates.hpp"
#include "landmarks/paris_grand_palais.hpp"
#include "landmarks/paris_invalides_dome.hpp"
#include "landmarks/paris_musee_orsay.hpp"
#include "landmarks/paris_invalides.hpp"
#include "landmarks/sf_palace_of_fine_arts.hpp"
#include "landmarks/sf_city_hall.hpp"
#include "landmarks/sf_de_young.hpp"
#include "landmarks/sf_columbus_tower.hpp"
#include "landmarks/paris_sacre_coeur.hpp"
#include "landmarks/paris_rich_1.hpp"
#include "landmarks/sf_rich_1.hpp"
#include "landmarks/sf_rich_2.hpp"
#include "landmarks/sf_conservatory_glasshouse.hpp"
#include "landmarks/sf_legion_of_honor.hpp"
#include "landmarks/sf_alcatraz.hpp"
#include "landmarks/paris_notre_dame_full.hpp"
#include "landmarks/paris_palais_garnier.hpp"
#include "landmarks/paris_arc_de_triomphe.hpp"
#include "landmarks/sf_civic_center.hpp"
#include "landmarks/paris_kit_recipes.hpp"
#include "landmarks/paris_moulin_rouge.hpp"
#include "landmarks/paris_opera_bastille.hpp"
#include "landmarks/sf_golden_gate.hpp"
#include "landmarks/sf_bay_bridge.hpp"
#include "landmarks/paris_saint_eustache.hpp"
#include "landmarks/paris_galeries_lafayette.hpp"
#include "landmarks/paris_lmf8.hpp"
#include "landmarks/paris_lmt34_notre_dame_des_victoires.hpp"
#include <atomic>
#include <chrono>
#include <cstdio>

namespace lmk {
static geo::Ring ringOf(const std::vector<double>& f) { geo::Ring r; for (size_t i = 0; i + 1 < f.size(); i += 2) r.push_back({f[i], f[i + 1]}); return r; }
static geo::Placement place(const Input& i, const HeightAt& h) {
  geo::EntryPlace E;
  if (i.hasFront) E.front = i.front;
  E.exactFront = i.exactFront;
  if (i.hasRotate) E.rotateDeg = i.rotateDeg;
  if (i.hasSize) E.size = std::array<double, 2>{i.sx, i.sz};
  if (i.hasHeight) E.height = i.height;
  E.offset = {i.offset[0], i.offset[1], i.offset[2]};
  E.scale = i.scale;
  if (i.hasInset) E.inset = i.inset;
  if (i.hasBaseY) E.baseY = i.baseY;
  E.bare = i.bare;
  geo::PlaceInput I;
  if (i.hasRing) I.ring = ringOf(i.ring);
  I.isUnion = i.isUnion;
  I.buildingHeight = i.buildingHeight;
  if (!i.holes.empty()) { std::vector<geo::Ring> hs; for (const auto& f : i.holes) hs.push_back(ringOf(f)); I.holes = hs; }
  I.pointX = i.pointX; I.pointZ = i.pointZ; I.atPoint = i.atPoint;
  return geo::placeLandmark(E, I, h);
}
bool owner(const Input& in, const HeightAt& h, double& cx, double& cz) {
  const geo::Placement p = place(in, h);
  cx = p.cx + p.ox; cz = p.cz + p.oz;
  if (std::getenv("GP_LMLOG")) std::fprintf(stderr, "[lmlog] resolve %s %.0f,%.0f ring=%d\n", in.proc.c_str(), cx, cz, (int)in.hasRing);  // GP_LMLOG: an entry placed (its owning tile follows)
  return true;
}
void stairway(const std::string& name, const std::vector<double>& line, double width, StairOut& out) {
  geo::MeshBuilder mb;
  geo::lyon::specialStairway(mb, name, line, width);
  out.positions = std::move(mb.positions); out.normals = std::move(mb.normals); out.uvs = std::move(mb.uvs); out.colors = std::move(mb.colors); out.indices = std::move(mb.indices);
}
bool host(const Input& in, const HeightAt& h, double& x, double& y, double& z, double& rotation) {
  const geo::Placement p = place(in, h);
  x = p.cx + p.ox; z = p.cz + p.oz; y = p.y; rotation = p.rotation;
  return true;
}
TUNE(double, DRAPE_EDGE, 4);  // landmarks.ts:1769 subdivideLong(mb, 4)
// coplanar.ts:190 subdivideLong: every triangle with an edge (in plan) longer than `max` split into four, up to 8 passes
static void subdivideLong(geo::MeshBuilder& mb, double max) {
  auto& P = mb.positions; auto& N = mb.normals; auto& U = mb.uvs; auto& C = mb.colors;
  const auto mid = [&](uint32_t a, uint32_t b) -> uint32_t {
    P.push_back((P[a * 3] + P[b * 3]) / 2); P.push_back((P[a * 3 + 1] + P[b * 3 + 1]) / 2); P.push_back((P[a * 3 + 2] + P[b * 3 + 2]) / 2);
    N.push_back(N[a * 3]); N.push_back(N[a * 3 + 1]); N.push_back(N[a * 3 + 2]);
    U.push_back((U[a * 2] + U[b * 2]) / 2); U.push_back((U[a * 2 + 1] + U[b * 2 + 1]) / 2);
    C.push_back(C[a * 4]); C.push_back(C[a * 4 + 1]); C.push_back(C[a * 4 + 2]); C.push_back(C[a * 4 + 3]);
    return (uint32_t)(P.size() / 3 - 1);
  };
  const auto len = [&](uint32_t a, uint32_t b) { return std::hypot(P[a * 3] - P[b * 3], P[a * 3 + 2] - P[b * 3 + 2]); };
  auto tris = mb.indices;
  for (int pass = 0; pass < 8; pass++) {
    decltype(tris) next; next.reserve(tris.size());
    bool split = false;
    for (size_t t = 0; t + 2 < tris.size(); t += 3) {
      const auto a = tris[t], b = tris[t + 1], c = tris[t + 2];
      if (std::max({len(a, b), len(b, c), len(c, a)}) <= max) { next.insert(next.end(), {a, b, c}); continue; }
      split = true;
      const auto ab = mid(a, b), bc = mid(b, c), ca = mid(c, a);
      next.insert(next.end(), {a, ab, ca, ab, b, bc, ca, bc, c, ab, bc, ca});
    }
    tris = std::move(next);
    if (!split) break;
  }
  mb.indices = std::move(tris);
}
// parisCivic cost: how many were built and the time they took (printed once at exit, to stderr)
static std::atomic<long> g_civicBuilt{0}, g_civicFailed{0}, g_civicNs{0};
static struct CivicStats {
  ~CivicStats() {
    const long n = g_civicBuilt.load();
    if (n > 0 || g_civicFailed.load() > 0)
      std::fprintf(stderr, "[parisCivic] built %ld, failed %ld, %.3f ms/entry (%.1f ms total)\n", n, g_civicFailed.load(), n ? g_civicNs.load() / 1e6 / n : 0.0, g_civicNs.load() / 1e6);
  }
} g_civicStats;
// one table: the dispatch AND the ported-name list (ground_port.h isPortedLandmark asks it), so the two cannot drift
using BuildFn = void (*)(geo::MeshBuilder& mb, const geo::Placement& p, const Input& in);
static const std::unordered_map<std::string, BuildFn>& table() {
  static const std::unordered_map<std::string, BuildFn> T = {
    {"colonneVendome", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::colonneVendome(mb); }},
    {"tourSaintJacques", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourSaintJacques(mb); }},
    {"flamelHouse", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::flamelHouse(mb, p.built); }},
    {"brutBand", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::brutBand(mb, p.built); }},
    {"brutGrey", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::brutGrey(mb, p.built); }},
    {"brutWarm", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::brutWarm(mb, p.built); }},
    {"brutWhite", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::brutWhite(mb, p.built); }},
    {"highriseBands", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::highriseBands(mb, p.built); }},
    {"highriseCream", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::highriseCream(mb, p.built); }},
    {"highriseGrey", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::highriseGrey(mb, p.built); }},
    {"highriseGrid", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::highriseGrid(mb, p.built); }},
    {"highriseSand", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::highriseSand(mb, p.built); }},
    {"highriseWhite", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::highriseWhite(mb, p.built); }},
    {"massenaBeige", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::massenaBeige(mb, p.built); }},
    {"massenaWhite", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch8_highrises::massenaWhite(mb, p.built); }},
    {"orguesBloc", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::orguesBloc(mb, p.built); }},
    {"tourTotem", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::tourTotem(mb, p.built); }},
    {"superItalie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::superItalie(mb, p.built); }},
    {"fdsRibbed", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::fdsRibbed(mb, p.built); }},
    {"fdsBanded", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::fdsBanded(mb, p.built); }},
    {"fdsBalcon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::fdsBalcon(mb, p.built); }},
    {"fdsBronze", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::fdsBronze(mb, p.built); }},
    {"fdsCristal", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::fdsCristal(mb, p.built); }},
    {"olympiadesBar", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::olympiadesBar(mb, p.built); }},
    {"tripode", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::tripode(mb, p.built); }},
    {"maineMontparnasse", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::maineMontparnasse(mb, p.built); }},
    {"fdsChimney", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::fdsChimney(mb, p.built); }},
    {"fdsHachette", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::fdsHachette(mb, p.built); }},
    {"fdsParisien", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_towers::fdsParisien(mb, p.built); }},
    {"coitTower", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::coitTower(mb, &p.built); }},
    {"goldenHydrant", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::goldenHydrant(mb, p.built); }},
    {"louvrePyramid", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::louvrePyramid(mb); }},
    {"louvrePalace", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::louvre_rich::louvrePalace(mb); }},
    {"palaisChaillot", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::palais_chaillot::palaisChaillot(mb); }},
    {"colonneDeJuillet", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::colonneDeJuillet(mb); }},
    {"institutDome", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::institutDome(mb); }},
    {"salesforceTower", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::salesforceTower(mb, p.built); }},
    {"transamericaPyramid", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::transamericaPyramid(mb, p.built); }},
    {"pompidou", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::pompidou(mb, p.built); }},
    {"hotelDeVille", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::rich1::hotelDeVilleRich(mb, p.built); }},
    {"madeleine", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::madeleine(mb, p.built); }},
    {"ferryBuilding", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::ferryBuilding(mb, p.built); }},
    {"montparnasse", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::far_montparnasse::montparnasse(mb); }},
    {"notreDame", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::far_notre_dame::notreDame(mb); }},
    {"pantheon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::far_pantheon::pantheon(mb); }},
    {"sacreCoeur", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::far_sacre_coeur::sacreCoeur(mb); }},
    {"eiffelTower", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; const int was = geo::LM_LEVEL; geo::LM_LEVEL = 3; geo::eiffelTowerFull(mb); geo::LM_LEVEL = was; }},   // the skyline's, past SKYLINE_SWAP: the same lattice, thicker bars
    {"eiffelTowerFull", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::eiffelTowerFull(mb); }},
    {"sutroTowerNear", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::sutroTowerNear(mb, &p.built); }},
    {"sainteChapelle", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::sainteChapelle(mb, p.built); }},
    {"institutWings", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::institutWings(mb, p.built); }},
    {"grandeArche", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::grandeArche(mb, p.built); }},
    {"areva", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::areva(mb, p.built); }},
    {"decouverte", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::decouverte(mb, p.built); }},
    {"halleFreyssinet", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::halleFreyssinet(mb, p.built); }},
    {"theatreChampsElysees", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::theatreChampsElysees(mb, p.built); }},
    {"hotelSale", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hotelSale(mb, p.built); }},
    {"porteDoree", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::porteDoree(mb, p.built); }},
    {"hotelToulouse", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hotelToulouse(mb, p.built); }},
    {"bonMarche", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bonMarche(mb, p.built); }},
    {"lutetia", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::lutetia(mb, p.built); }},
    {"medicisFountain", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::medicisFountain(mb, p.built); }},
    {"palaisFemme", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::palaisFemme(mb, p.built); }},
    {"bataclan", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bataclan(mb, p.built); }},
    {"cafeDeFlore", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cafeDeFlore(mb, p.built); }},
    {"lesDeuxMagots", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::lesDeuxMagots(mb, p.built); }},
    {"fouquets", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::fouquets(mb, p.built); }},
    {"laCoupole", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::laCoupole(mb, p.built); }},
    {"leDome", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::leDome(mb, p.built); }},
    {"laRotonde", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::laRotonde(mb, p.built); }},
    {"maxims", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::maxims(mb, p.built); }},
    {"bouillonChartier", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bouillonChartier(mb, p.built); }},
    {"laduree", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::laduree(mb, p.built); }},
    {"bercyMinistry", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bercyMinistry(mb, p.built); }},
    {"grandRex", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::grandRex(mb, p.built); }},
    {"galliera", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::galliera(mb, p.built); }},
    {"gallieraSquare", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::gallieraSquare(mb, p.built); }},
    {"palaisAlma", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::palaisAlma(mb, p.built); }},
    {"russianCentreBlock", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::russianCentreBlock(mb, p.built); }},
    {"canopee", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::canopee(mb, p.built); }},
    {"cathedraleSaintEtienne", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::cathedraleSaintEtienne(mb, p.built); }},
    {"synagogueBuffault", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueBuffault(mb, p.built); }},
    {"synagogueSainteIsaure", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueSainteIsaure(mb, p.built); }},
    {"synagogueMichkenot", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueMichkenot(mb, p.built); }},
    {"synagogueBelleville", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueBelleville(mb, p.built); }},
    {"synagogueNeuilly", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueNeuilly(mb, p.built); }},
    {"eglisesSaintsArchanges", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::eglisesSaintsArchanges(mb, p.built); }},
    {"synagogueChasseloup", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueChasseloup(mb, p.built); }},
    {"eglisesSaintSava", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::eglisesSaintSava(mb, p.built); }},
    {"cathedraleArmenienne", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::cathedraleArmenienne(mb, p.built); }},
    {"templeAntoiniste", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::templeAntoiniste(mb, p.built); }},
    {"templeAntoiniste17", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::templeAntoiniste17(mb, p.built); }},
    {"templeAntoiniste19", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::templeAntoiniste19(mb, p.built); }},
    {"egliseSaintSerge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::egliseSaintSerge(mb, p.built); }},
    {"synagogueMjlf", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueMjlf(mb, p.built); }},
    {"synagogueLesPortesDeLaPaix", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueLesPortesDeLaPaix(mb, p.built); }},
    {"synagogueRashi", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueRashi(mb, p.built); }},
    {"synagogueMichkenotYaacov", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueMichkenotYaacov(mb, p.built); }},
    {"egliseArmenienneIssy", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::egliseArmenienneIssy(mb, p.built); }},
    {"egliseSaintNicolasBoulogne", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::egliseSaintNicolasBoulogne(mb, p.built); }},
    {"egliseSaintSeraphinSarov", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::egliseSaintSeraphinSarov(mb, p.built); }},
    {"chapelleHumanite", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::chapelleHumanite(mb, p.built); }},
    {"synagogueCopernic", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::synagogueCopernic(mb, p.built); }},
    {"theatreTourEiffel", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::theatreTourEiffel(mb, p.built); }},
    {"cremationPereLachaise", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::cremationPereLachaise(mb, p.built); }},
    {"templeAmitie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeAmitie(mb, p.built); }},
    {"immeubleTheosophique", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::immeubleTheosophique(mb, p.built); }},
    {"palaisRoyal", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::palaisRoyal(mb, p.built); }},
    {"bourbonCourts", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bourbonCourts(mb, p.built); }},
    {"maisonRadio", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::maisonRadio(mb, p.built); }},
    {"luxembourgMuseum", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::luxembourgMuseum(mb, p.built); }},
    {"luxembourgOrangerie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::luxembourgOrangerie(mb, p.built); }},
    {"louxor", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::louxor(mb, p.built); }},
    {"foliesBergere", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::foliesBergere(mb, p.built); }},
    {"bhv", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bhv(mb, p.built); }},
    {"plazaAthenee", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::plazaAthenee(mb, p.built); }},
    {"homeHamonicMasson", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::homeHamonicMasson(mb, p.built); }},
    {"paquebot", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::paquebot(mb, p.built); }},
    {"liszt7", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::liszt7(mb, p.built); }},
    {"stHonore352", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::stHonore352(mb, p.built); }},
    {"palaisBerlitz", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::palaisBerlitz(mb, p.built); }},
    {"hennebique", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hennebique(mb, p.built); }},
    {"cercleNationalArmees", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cercleNationalArmees(mb, p.built); }},
    {"liszt3", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::liszt3(mb, p.built); }},
    {"creditLyonnais", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::creditLyonnais(mb, p.built); }},
    {"stHonore368", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::stHonore368(mb, p.built); }},
    {"felixPotin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::felixPotin(mb, p.built); }},
    {"hotelFauchon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hotelFauchon(mb, p.built); }},
    {"lesueurOperaBlock", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::lesueurOperaBlock(mb, p.built); }},
    {"carreauTemple", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::carreauTemple(mb, p.built); }},
    {"courComptes", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::courComptes(mb, p.built); }},
    {"malesherbes5", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::malesherbes5(mb, p.built); }},
    {"lePigalle", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::lePigalle(mb, p.built); }},
    {"posteLouvre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::posteLouvre(mb, p.built); }},
    {"elysee", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::elysee(mb, p.built); }},
    {"stMicroMontrouge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::stMicroMontrouge(mb, p.built); }},
    {"lumiereBercy", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::lumiereBercy(mb, p.built); }},
    {"passyKennedy", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::passyKennedy(mb, p.built); }},
    {"tribunalCommerce", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tribunalCommerce(mb, p.built); }},
    {"franceTelevisions", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::franceTelevisions(mb, p.built); }},
    {"tourDGA", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourDGA(mb, p.built); }},
    {"tourLaSabliere", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourLaSabliere(mb, p.built); }},
    {"grandsMoulins", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::grandsMoulins(mb, p.built); }},
    {"orangeBridge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::orangeBridge(mb, p.built); }},
    {"bourseTravail", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bourseTravail(mb, p.built); }},
    {"rochechouart", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::rochechouart(mb, p.built); }},
    {"hyattEtoile", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hyattEtoile(mb, p.built); }},
    {"creditMutuelBerthier", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::creditMutuelBerthier(mb, p.built); }},
    {"weworkFrance", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::weworkFrance(mb, p.built); }},
    {"keiko", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::keiko(mb, p.built); }},
    {"nuagesTower", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::nuagesTower(mb, p.built); }},
    {"operaComique", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::operaComique(mb, p.built); }},
    {"cigale", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cigale(mb, p.built); }},
    {"olympia", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::olympia(mb, p.built); }},
    {"chateletTheatre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::chateletTheatre(mb, p.built); }},
    {"theatreDeLaVille", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::theatreDeLaVille(mb, p.built); }},
    {"hotelMonnaie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hotelMonnaie(mb, p.built); }},
    {"tourEria", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourEria(mb, p.built); }},
    {"laPacific", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::laPacific(mb, p.built); }},
    {"observatoire", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::observatoire(mb, p.built); }},
    {"egalite", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egalite(mb, p.built); }},
    {"tourFranklin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourFranklin(mb, p.built); }},
    {"tourEmblem", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourEmblem(mb, p.built); }},
    {"observatoireFountain", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::observatoireFountain(mb, p.built); }},
    {"lapinAgile", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::lapinAgile(mb, p.built); }},
    {"tourBasalte", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourBasalte(mb, p.built); }},
    {"societeGenerale", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::societeGenerale(mb, p.built); }},
    {"lesGemeaux", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::lesGemeaux(mb, p.built); }},
    {"legionHonneur", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::legionHonneur(mb, p.built); }},
    {"campusea", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::campusea(mb, p.built); }},
    {"tourVoltaire", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourVoltaire(mb, p.built); }},
    {"tourSequoia", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourSequoia(mb, p.built); }},
    {"brongniart", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::brongniart(mb, p.built); }},
    {"espace21", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::espace21(mb, p.built); }},
    {"quartierAudranB", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::quartierAudranB(mb, p.built); }},
    {"quartierAudranA", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::quartierAudranA(mb, p.built); }},
    {"drouot", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::drouot(mb, p.built); }},
    {"leColisee", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::leColisee(mb, p.built); }},
    {"apollonia", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::apollonia(mb, p.built); }},
    {"residenceLouisPouey", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::residenceLouisPouey(mb, p.built); }},
    {"tokyoParvis", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tokyoParvis(mb, p.built); }},
    {"odeon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::odeon(mb, p.built); }},
    {"marcheSaintGermain", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::marcheSaintGermain(mb, p.built); }},
    {"iena", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::iena(mb, p.built); }},
    {"hotelBeauvau", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hotelBeauvau(mb, p.built); }},
    {"lePacifique", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::lePacifique(mb, p.built); }},
    {"tourIdemia", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourIdemia(mb, p.built); }},
    {"tourPascalB", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourPascalB(mb, p.built); }},
    {"tourPascalA", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourPascalA(mb, p.built); }},
    {"hotelRenaissance", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hotelRenaissance(mb, p.built); }},
    {"residenceVision80", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::residenceVision80(mb, p.built); }},
    {"tourEnedis", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourEnedis(mb, p.built); }},
    {"residenceMarechalLeclerc", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::residenceMarechalLeclerc(mb, p.built); }},
    {"residenceLesDauphins", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::residenceLesDauphins(mb, p.built); }},
    {"kupkaC", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::kupkaC(mb, p.built); }},
    {"kupkaAB", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::kupkaAB(mb, p.built); }},
    {"defensePlaza", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defensePlaza(mb, p.built); }},
    {"tinoSculptures", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::tinoSculptures(mb, p.built); }},
    {"tinoStar", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::tinoStar(mb, p.built); }},
    {"tinoBay", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::tinoBay(mb, p.built); }},
    {"arsenalBoatsNorth", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::arsenalBoatsNorth(mb, p.built); }},
    {"arsenalBoatsSouth", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::arsenalBoatsSouth(mb, p.built); }},
    {"ajaccioStele", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::ajaccioStele(mb, p.built); }},
    {"ajaccioGroup", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::ajaccioGroup(mb, p.built); }},
    {"ajaccioBust", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::ajaccioBust(mb, p.built); }},
    {"boucicautKiosk", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::boucicautKiosk(mb, p.built); }},
    {"boucicautMonument", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::boucicautMonument(mb, p.built); }},
    {"fontaineVierge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::fontaineVierge(mb, p.built); }},
    {"vivianiStones", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::vivianiStones(mb, p.built); }},
    {"robinierCrutch", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::robinierCrutch(mb, p.built); }},
    {"vivianiFontaine", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::vivianiFontaine(mb, p.built); }},
    {"anneFrankPergola", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::anneFrankPergola(mb, p.built); }},
    {"cainLapidaire", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch5_parks::cainLapidaire(mb, p.built); }},
    {"versaillesPetitTrianon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesPetitTrianon(mb, p.built); }},
    {"hameauMaisonReine", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauMaisonReine(mb, p.built); }},
    {"hameauBillard", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauBillard(mb, p.built); }},
    {"hameauMoulin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauMoulin(mb, p.built); }},
    {"hameauRechauffoir", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauRechauffoir(mb, p.built); }},
    {"hameauBoudoir", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauBoudoir(mb, p.built); }},
    {"hameauLaiterie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauLaiterie(mb, p.built); }},
    {"hameauColombier", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauColombier(mb, p.built); }},
    {"hameauGarde", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauGarde(mb, p.built); }},
    {"hameauFerme", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauFerme(mb, p.built); }},
    {"hameauMarlborough", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hameauMarlborough(mb, p.built); }},
    {"grandeGalerieEvolution", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_evolution::grandeGalerieEvolution(mb, p.built); }},
    {"avrayFontaine", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::avrayFontaine(mb, p.built); }},
    {"cloudGate", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cloudGate(mb, p.built); }},
    {"cloudFronton", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cloudFronton(mb, p.built); }},
    {"breteuil", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::breteuil(mb, p.built); }},
    {"sevresMusee", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::sevresMusee(mb, p.built); }},
    {"sevresMairie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::sevresMairie(mb, p.built); }},
    {"chavilleMairie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::chavilleMairie(mb, p.built); }},
    {"avrayMairie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::avrayMairie(mb, p.built); }},
    {"cloudRond", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cloudRond(mb, p.built); }},
    {"cloudReservoir", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cloudReservoir(mb, p.built); }},
    {"templeTeoChew", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeTeoChew(mb, p.built); }},
    {"templeAmour", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeAmour(mb, p.built); }},
    {"centreEuropeenJudaisme", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::centreEuropeenJudaisme(mb, p.built); }},
    {"centreCulturelMusulman", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::centreCulturelMusulman(mb, p.built); }},
    {"synagogueLevallois", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::synagogueLevallois(mb, p.built); }},
    {"bourbonGate", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bourbonGate(mb, p.built); }},
    {"hotelGrandOrient", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hotelGrandOrient(mb, p.built); }},
    {"synagogueNazareth", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::synagogueNazareth(mb, p.built); }},
    {"ministereCulture", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_ministere_culture::ministereCulture(mb, p.built); }},
    {"pagodeAsiatiqueRouge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::pagodeAsiatiqueRouge(mb, p.built); }},
    {"bnfEsplanadeDeck", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_landscape::bnfEsplanadeDeck(mb, p.built); }},
    {"squareVertGalant", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_landscape::squareVertGalant(mb, p.built); }},
    {"pavillonLenotre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_champs_pavilions::pavillonLenotre(mb, p.built); }},
    {"pavillonLaurent", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_champs_pavilions::pavillonLaurent(mb, p.built); }},
    {"pavillonLedoyen", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_champs_pavilions::pavillonLedoyen(mb, p.built); }},
    {"theatreConcorde", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_champs_pavilions::theatreConcorde(mb, p.built); }},
    {"pavillonGabriel", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_champs_pavilions::pavillonGabriel(mb, p.built); }},
    {"egliseSaintPierre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseSaintPierre(mb, p.built); }},
    {"hallSaintMartin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_iron_halls::hallSaintMartin(mb, p.built); }},
    {"hallSaintQuentin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_iron_halls::hallSaintQuentin(mb, p.built); }},
    {"hallSecretan", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_iron_halls::hallSecretan(mb, p.built); }},
    {"egliseSaintMarcel", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseSaintMarcel(mb, p.built); }},
    {"citeRefugeArmeeDuSalut", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_refuge::citeRefugeArmeeDuSalut(mb, p.built); }},
    {"porcelaineriesClignancourt", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::porcelaineriesClignancourt(mb, p.built); }},
    {"hotelMeridienEtoile", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_towers::hotelMeridienEtoile(mb, p.built); }},
    {"tourHorizons", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::audit_towers::tourHorizons(mb, p.built); }},
    {"egliseTrinite", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseTrinite(mb, p.built); }},
    {"unescoEnclosure", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch2_unesco_enclosure::unescoEnclosure(mb, p.built); }},
    {"egliseSuedoise", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseSuedoise(mb, p.built); }},
    {"tourCoupoleFar", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch7_defense::tourCoupoleFar(mb, p.built); }},
    {"tourTriangle", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch7_defense::tourTriangle(mb, p.built); }},
    {"defenseGreen", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch7_defense::defenseGreen(mb, p.built); }},
    {"egliseDanoise", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseDanoise(mb, p.built); }},
    {"egliseBonSecours", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseBonSecours(mb, p.built); }},
    {"marigny", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_fronts::marigny(mb, p.built); }},
    {"varietes", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_fronts::varietes(mb, p.built); }},
    {"gymnase", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_fronts::gymnase(mb, p.built); }},
    {"trianonRochechouart", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_fronts::trianonRochechouart(mb, p.built); }},
    {"mogador", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_fronts::mogador(mb, p.built); }},
    {"casinoParis", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_fronts::casinoParis(mb, p.built); }},
    {"sallePleyel", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_fronts::sallePleyel(mb, p.built); }},
    {"conseilDoor", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_fronts::conseilDoor(mb, p.built); }},
    {"quaiOrsay", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_fronts::quaiOrsay(mb, p.built); }},
    {"museeCernuschi", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch4_hotels::museeCernuschi(mb, p.built); }},
    {"museeCamondo", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch4_hotels::museeCamondo(mb, p.built); }},
    {"hotelBiron", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch4_hotels::hotelBiron(mb, p.built); }},
    {"maisonBalzac", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch4_hotels::maisonBalzac(mb, p.built); }},
    {"vieRomantique", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch4_hotels::vieRomantique(mb, p.built); }},
    {"museeMoreau", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch4_hotels::museeMoreau(mb, p.built); }},
    {"museeBourdelle", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch4_hotels::museeBourdelle(mb, p.built); }},
    {"museeZadkine", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch4_hotels::museeZadkine(mb, p.built); }},
    {"maisonLaRoche", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch4_hotels::maisonLaRoche(mb, p.built); }},
    {"atlantiqueTwinEast", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::montsud_atlantique::atlantiqueTwinEast(mb, p.built); }},
    {"atlantiqueTwinWest", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::montsud_atlantique::atlantiqueTwinWest(mb, p.built); }},
    {"sncfCampus", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::montsud_atlantique::sncfCampus(mb, p.built); }},
    {"sncfCampusCourt", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::montsud_atlantique::sncfCampusCourt(mb, p.built); }},
    {"mercureDrum", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::montsud_atlantique::mercureDrum(mb, p.built); }},
    {"amundiVaugirard", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::montsud_atlantique::amundiVaugirard(mb, p.built); }},
    {"bofillCatalogne", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::montsud_atlantique::bofillCatalogne(mb, p.built); }},
    {"bofillCatalogneSouth", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::montsud_atlantique::bofillCatalogneSouth(mb, p.built); }},
    {"bofillCatalogneGlazed", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::montsud_atlantique::bofillCatalogneGlazed(mb, p.built); }},
    {"canalPasserelleBirkin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::canal_saint_martin::canalPasserelleBirkin(mb, p.built); }},
    {"canalPasserelleSchneider", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::canal_saint_martin::canalPasserelleSchneider(mb, p.built); }},
    {"canalPasserelleRiva", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::canal_saint_martin::canalPasserelleRiva(mb, p.built); }},
    {"canalPasserelleArletty", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::canal_saint_martin::canalPasserelleArletty(mb, p.built); }},
    {"canalPasserelleMorgan", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::canal_saint_martin::canalPasserelleMorgan(mb, p.built); }},
    {"canalPasserelleVillette", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::canal_saint_martin::canalPasserelleVillette(mb, p.built); }},
    {"canalQuaysMarais", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::canal_saint_martin::canalQuaysMarais(mb, p.built); }},
    {"canalQuaysRecollets", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::canal_saint_martin::canalQuaysRecollets(mb, p.built); }},
    {"canalQuaysCombat", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::canal_saint_martin::canalQuaysCombat(mb, p.built); }},
    {"luxembourgBassin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::venues_gardens::luxembourgBassin(mb, p.built); }},
    {"luxembourgKiosque", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::venues_gardens::luxembourgKiosque(mb, p.built); }},
    {"tuileriesBassinRond", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::venues_gardens::tuileriesBassinRond(mb, p.built); }},
    {"tuileriesOctogone", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::venues_gardens::tuileriesOctogone(mb, p.built); }},
    {"tuileriesKiosk", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::venues_gardens::tuileriesKiosk(mb, p.built); }},
    {"naumachie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::venues_gardens::naumachie(mb, p.built); }},
    {"charlieParker", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::charlieParker(mb, p.built); }},
    {"vasque", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::vasque(mb, p.built); }},
    {"tunisieBooks", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::tunisieBooks(mb, p.built); }},
    {"chronos10", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::chronos10(mb, p.built); }},
    {"mindAccumulation", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::mindAccumulation(mb, p.built); }},
    {"tierraDeMexico", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::tierraDeMexico(mb, p.built); }},
    {"rougemontEspaces", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::rougemontEspaces(mb, p.built); }},
    {"globeSymbolique", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::globeSymbolique(mb, p.built); }},
    {"spheradesWest", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::spheradesWest(mb, p.built); }},
    {"spheradesEast", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::bugs_artworks::spheradesEast(mb, p.built); }},
    {"egliseBillettes", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseBillettes(mb, p.built); }},
    {"templeRencontre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeRencontre(mb, p.built); }},
    {"passagePanoramas", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_passages::passagePanoramas(mb, p.built); }},
    {"passageJouffroy", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_passages::passageJouffroy(mb, p.built); }},
    {"galerieVivienne", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_passages::galerieVivienne(mb, p.built); }},
    {"arenesWestWall", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_arenes_wall::arenesWestWall(mb, p.built); }},
    {"citeMusique", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch6_cite::citeMusique(mb, p.built); }},
    {"lechevallierBust", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::lechevallierBust(mb, p.built); }},
    {"jauresPuteaux", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::jauresPuteaux(mb, p.built); }},
    {"versaillesNeptune", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesNeptune(mb, p.built); }},
    {"versaillesFontaineSaintLouis", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesFontaineSaintLouis(mb, p.built); }},
    {"versaillesParterreMidi", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesParterreMidi(mb, p.built); }},
    {"versaillesParterreNord", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesParterreNord(mb, p.built); }},
    {"versaillesTheatreEau", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesTheatreEau(mb, p.built); }},
    {"versaillesEnfantsDores", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesEnfantsDores(mb, p.built); }},
    {"versaillesTroisFontaines", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesTroisFontaines(mb, p.built); }},
    {"versaillesBassinDomes", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesBassinDomes(mb, p.built); }},
    {"versaillesObeliscBasin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesObeliscBasin(mb, p.built); }},
    {"versaillesBassinDauphin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesBassinDauphin(mb, p.built); }},
    {"versaillesBassinFranceTriomphante", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesBassinFranceTriomphante(mb, p.built); }},
    {"versaillesRimPlatFond", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesRimPlatFond(mb, p.built); }},
    {"versaillesRimFerACheval", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesRimFerACheval(mb, p.built); }},
    {"versaillesRimTrefle", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesRimTrefle(mb, p.built); }},
    {"versaillesRimPetiteGerbe", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesRimPetiteGerbe(mb, p.built); }},
    {"versaillesRimLaocoon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesRimLaocoon(mb, p.built); }},
    {"versaillesFontaineEnfantsOiseaux", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesFontaineEnfantsOiseaux(mb, p.built); }},
    {"versaillesFontaineEnfantsPoissons", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesFontaineEnfantsPoissons(mb, p.built); }},
    {"versaillesFontaineAmour", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesFontaineAmour(mb, p.built); }},
    {"versaillesPavillonFrancais", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesPavillonFrancais(mb, p.built); }},
    {"versaillesPavillonFrais", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesPavillonFrais(mb, p.built); }},
    {"versaillesBuffetEau", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesBuffetEau(mb, p.built); }},
    {"versaillesGrandeEcurie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesGrandeEcurie(mb, p.built); }},
    {"versaillesPetiteEcurie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesPetiteEcurie(mb, p.built); }},
    {"versaillesEcuriesReine", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesEcuriesReine(mb, p.built); }},
    {"versaillesRecollets", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesRecollets(mb, p.built); }},
    {"versaillesGrandCommunPlan", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesGrandCommunPlan(mb, p.built); }},
    {"versaillesChancellerie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesChancellerie(mb, p.built); }},
    {"versaillesGuerreMarine", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesGuerreMarine(mb, p.built); }},
    {"versaillesAffairesEtrangeres", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesAffairesEtrangeres(mb, p.built); }},
    {"versaillesChefferieGenie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesChefferieGenie(mb, p.built); }},
    {"versaillesJeuDePaume", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesJeuDePaume(mb, p.built); }},
    {"versaillesHotelDeVille", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesHotelDeVille(mb, p.built); }},
    {"versaillesMinistres", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesMinistres(mb, p.built); }},
    {"versaillesGrandCommun", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesGrandCommun(mb, p.built); }},
    {"versaillesReservoirs", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesReservoirs(mb, p.built); }},
    {"versaillesMontansier", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesMontansier(mb, p.built); }},
    {"versaillesSaintLouis", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesSaintLouis(mb, p.built); }},
    {"versaillesNotreDame", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesNotreDame(mb, p.built); }},
    {"brassensHalls", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::brassensHalls(mb, p.built); }},
    {"closHut", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::closHut(mb, p.built); }},
    {"brassensAmphi", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::brassensAmphi(mb, p.built); }},
    {"bagatelleRocher", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bagatelleRocher(mb, p.built); }},
    {"kahnVillage", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::kahnVillage(mb, p.built); }},
    {"kahnSerre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::kahnSerre(mb, p.built); }},
    {"billancourtParasols", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::billancourtParasols(mb, p.built); }},
    {"cloudCascade", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cloudCascade(mb, p.built); }},
    {"cloudBasins", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cloudBasins(mb, p.built); }},
    {"cloudGrandJet", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cloudGrandJet(mb, p.built); }},
    {"bellevilleCascade", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bellevilleCascade(mb, p.built); }},
    {"bellevilleBelvedere", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bellevilleBelvedere(mb, p.built); }},
    {"bellevilleVines", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bellevilleVines(mb, p.built); }},
    {"batignollesRocks", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::batignollesRocks(mb, p.built); }},
    {"batignollesKiosk", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::batignollesKiosk(mb, p.built); }},
    {"serresAuteuil", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::serresAuteuil(mb, p.built); }},
    {"acclimVoliere", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::acclimVoliere(mb, p.built); }},
    {"acclimSeoul", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::acclimSeoul(mb, p.built); }},
    {"acclimRocher", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::acclimRocher(mb, p.built); }},
    {"versaillesPointDuJour", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesPointDuJour(mb, p.built); }},
    {"versaillesFontaineDuSoir", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesFontaineDuSoir(mb, p.built); }},
    {"versaillesCouronnes", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesCouronnes(mb, p.built); }},
    {"versaillesCouronnesOuest", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesCouronnesOuest(mb, p.built); }},
    {"signauxLumineux", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::signauxLumineux(mb, p.built); }},
    {"slatSerra", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::slatSerra(mb, p.built); }},
    {"burenCarrefour", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::burenCarrefour(mb, p.built); }},
    {"burenRonde", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::burenRonde(mb, p.built); }},
    {"utsurohiMiyawaki", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::utsurohiMiyawaki(mb, p.built); }},
    {"cheminees", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cheminees(mb, p.built); }},
    {"voitureLampadaireBufalino", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::voitureLampadaireBufalino(mb, p.built); }},
    {"pointCroissance", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::pointCroissance(mb, p.built); }},
    {"defonce", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defonce(mb, p.built); }},
    {"defenseToscano", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseToscano(mb, p.built); }},
    {"defenseMiro", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseMiro(mb, p.built); }},
    {"defensePouvreau", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defensePouvreau(mb, p.built); }},
    {"defenseLieuxDuCorps", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseLieuxDuCorps(mb, p.built); }},
    {"defenseHercules", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseHercules(mb, p.built); }},
    {"defenseDameLune", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseDameLune(mb, p.built); }},
    {"defenseTerreDerbre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseTerreDerbre(mb, p.built); }},
    {"defenseGrenouille", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseGrenouille(mb, p.built); }},
    {"defenseOphelie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseOphelie(mb, p.built); }},
    {"defenseDanse", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseDanse(mb, p.built); }},
    {"defenseSomnambule", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseSomnambule(mb, p.built); }},
    {"defenseHommesCite", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseHommesCite(mb, p.built); }},
    {"defenseCorolles", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseCorolles(mb, p.built); }},
    {"defenseDialogue", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::defenseDialogue(mb, p.built); }},
    {"venetLignes", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::venetLignes(mb, p.built); }},
    {"sculpteurDeNuages", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::sculpteurDeNuages(mb, p.built); }},
    {"tracesDeNosPeres", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tracesDeNosPeres(mb, p.built); }},
    {"afterOlympia", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::afterOlympia(mb, p.built); }},
    {"cubeSphereGold", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cubeSphereGold(mb, p.built); }},
    {"bc1Jakober", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bc1Jakober(mb, p.built); }},
    {"bancPublic", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bancPublic(mb, p.built); }},
    {"nympheasPhilolaos", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::nympheasPhilolaos(mb, p.built); }},
    {"oiseauMecanique", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::oiseauMecanique(mb, p.built); }},
    {"versaillesFontaineQuatrePaves", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesFontaineQuatrePaves(mb, p.built); }},
    {"oiseauJaz", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::oiseauJaz(mb, p.built); }},
    {"perronetStatue", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::perronetStatue(mb, p.built); }},
    {"perspectiveKaravan", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::perspectiveKaravan(mb, p.built); }},
    {"beaugrenellePont", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_malls::beaugrenellePont(mb, p.built); }},
    {"beaugrenelleMagnetic", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_malls::beaugrenelleMagnetic(mb, p.built); }},
    {"beaugrenelleLinois", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_malls::beaugrenelleLinois(mb, p.built); }},
    {"grandEcran", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_malls::grandEcran(mb, p.built); }},
    {"gaulleCourbevoie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::gaulleCourbevoie(mb, p.built); }},
    {"martyrsResistance", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::martyrsResistance(mb, p.built); }},
    {"gaullePuteaux", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::gaullePuteaux(mb, p.built); }},
    {"templeSaintPaulMontmartre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeSaintPaulMontmartre(mb, p.built); }},
    {"ircamTower", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch7_institutes::ircamTower(mb, p.built); }},
    {"institutOceano", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch7_institutes::institutOceano(mb, p.built); }},
    {"institutArt", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch7_institutes::institutArt(mb, p.built); }},
    {"chaiseRouge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::chaiseRouge(mb, p.built); }},
    {"totemCastelbajac", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::totemCastelbajac(mb, p.built); }},
    {"templePlaisance", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templePlaisance(mb, p.built); }},
    {"templePetiteEtoile", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templePetiteEtoile(mb, p.built); }},
    {"versaillesColonnade", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesColonnade(mb, p.built); }},
    {"theLink", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::theLink(mb, p.built); }},
    {"trinity", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::trinity(mb, p.built); }},
    {"templeNeuilly", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeNeuilly(mb, p.built); }},
    {"templeFoyerAme", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeFoyerAme(mb, p.built); }},
    {"templeLuxembourg", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeLuxembourg(mb, p.built); }},
    {"fondationCartier", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_cartier::fondationCartier(mb, p.built); }},
    {"ensErnests", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_hospitals::ensErnests(mb, p.built); }},
    {"hegpGlass", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_hospitals::hegpGlass(mb, p.built); }},
    {"lariboisiereGallery", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_hospitals::lariboisiereGallery(mb, p.built); }},
    {"saintGobain", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::saintGobain(mb, p.built); }},
    {"majunga", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::majunga(mb, p.built); }},
    {"templeRocher", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_parks::templeRocher(mb, p.built); }},
    {"templeKiosk", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_parks::templeKiosk(mb, p.built); }},
    {"rochersDansLeCiel", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_parks::rochersDansLeCiel(mb, p.built); }},
    {"legallObelisk", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_parks::legallObelisk(mb, p.built); }},
    {"lambertJet", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_parks::lambertJet(mb, p.built); }},
    {"eoleCourts", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_parks::eoleCourts(mb, p.built); }},
    {"chapeauEve", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch3_parks::chapeauEve(mb, p.built); }},
    {"hekla", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::hekla(mb, p.built); }},
    {"granite", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::granite(mb, p.built); }},
    {"carpeDiem", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::carpeDiem(mb, p.built); }},
    {"villetteDragon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::villetteDragon(mb, p.built); }},
    {"ranelaghManege", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::ranelaghManege(mb, p.built); }},
    {"ranelaghKiosk", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::ranelaghKiosk(mb, p.built); }},
    {"montsourisCascade", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::montsourisCascade(mb, p.built); }},
    {"mireDuSud", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::mireDuSud(mb, p.built); }},
    {"gloriette", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::gloriette(mb, p.built); }},
    {"citroenJets", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::citroenJets(mb, p.built); }},
    {"citroenBallon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::citroenBallon(mb, p.built); }},
    {"buttesGrotto", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::buttesGrotto(mb, p.built); }},
    {"brassensBullWest", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::bull(mb, p.built); }},
    {"brassensBullEast", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::bull(mb, p.built); }},
    {"brassensBelfry", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::brassensBelfry(mb, p.built); }},
    {"bercyRails", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::bercyRails(mb, p.built); }},
    {"acclimKiosk", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::ranelaghKiosk(mb, p.built); }},
    {"tourCoupole", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourCoupole(mb, p.built); }},
    {"tourAlto", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourAlto(mb, p.built); }},
    {"templeBatignolles", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeBatignolles(mb, p.built); }},
    {"templeBelleville", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeBelleville(mb, p.built); }},
    {"monceauGateCourcelles", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::parkGate(mb, p.built); }},
    {"monceauGateVanDyck", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::parkGate(mb, p.built); }},
    {"monceauGateRuysdael", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::parkGate(mb, p.built); }},
    {"monceauGateVelasquez", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::parkGate(mb, p.built); }},
    {"monceauBridge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::monceauBridge(mb, p.built); }},
    {"monceauArcade", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::monceauArcade(mb, p.built); }},
    {"monceauPyramid", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch1_parks::monceauPyramid(mb, p.built); }},
    {"tourFirst", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourFirst(mb, p.built); }},
    {"malakoffSlab", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch12_buildings::malakoffSlab(mb, p.built); }},
    {"palatino", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch12_buildings::palatino(mb, p.built); }},
    {"perretFranklin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch12_buildings::perretFranklin(mb, p.built); }},
    {"boisLePretre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::boisLePretre(mb, p.built); }},
    {"woodUp", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::woodUp(mb, p.built); }},
    {"heronBuilding", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::heronBuilding(mb, p.built); }},
    {"fondationEtatsUnis", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::fondationEtatsUnis(mb, p.built); }},
    {"archivesParis", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::archivesParis(mb, p.built); }},
    {"usineElevatrice", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::usineElevatrice(mb, p.built); }},
    {"chateauEauMontmartre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::chateauEauMontmartre(mb, p.built); }},
    {"montsudVaugirardSlab", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::vaugirardSlab(mb, p.built); }},
    {"gareMontparnasseSlab", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::gareMontparnasseSlab(mb, p.built); }},
    {"mouchotte", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch11_buildings::mouchotte(mb, p.built); }},
    {"tourMattei", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_photo_towers::tourMattei(mb, p.built); }},
    {"tourMirabeau", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_photo_towers::tourMirabeau(mb, p.built); }},
    {"hautMesnil", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_photo_towers::hautMesnil(mb, p.built); }},
    {"superMontparnasse", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_photo_towers::superMontparnasse(mb, p.built); }},
    {"tourSequana", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_towers::tourSequana(mb, p.built); }},
    {"tourVandrezanne", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_towers::tourVandrezanne(mb, p.built); }},
    {"tourItalie37", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_towers::tourItalie37(mb, p.built); }},
    {"tourMercuriales", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_towers::tourMercuriales(mb, p.built); }},
    {"tourAlbert", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_towers::tourAlbert(mb, p.built); }},
    {"superChapelle", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_towers::superChapelle(mb, p.built); }},
    {"pullmanMontparnasse", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch9_towers::pullmanMontparnasse(mb, p.built); }},
    {"templeAnnonciation", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeAnnonciation(mb, p.built); }},
    {"templePentemont", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templePentemont(mb, p.built); }},
    {"templeRedemption", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeRedemption(mb, p.built); }},
    {"templeSaintEsprit", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeSaintEsprit(mb, p.built); }},
    {"templeEtoile", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::templeEtoile(mb, p.built); }},
    {"fetesGrey", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::fetes::fetesGrey(mb, p.built); }},
    {"fetesCream19", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::fetes::fetesCream19(mb, p.built); }},
    {"fetesCream18", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::fetes::fetesCream18(mb, p.built); }},
    {"fetesCream17", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::fetes::fetesCream17(mb, p.built); }},
    {"fetesCream16", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::fetes::fetesCream16(mb, p.built); }},
    {"fetesCream15", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::fetes::fetesCream15(mb, p.built); }},
    {"fetesOuest", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::fetes::fetesOuest(mb, p.built); }},
    {"fetesNord", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::fetes::fetesNord(mb, p.built); }},
    {"tourFetes", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::fetes::tourFetes(mb, p.built); }},
    {"tourVandrezanne2", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch10_towers::tourVandrezanne2(mb, p.built); }},
    {"tourQuaiSeine", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch10_towers::tourQuaiSeine(mb, p.built); }},
    {"tourBred", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch10_towers::tourBred(mb, p.built); }},
    {"tourBlanqui", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch10_towers::tourBlanqui(mb, p.built); }},
    {"marriottRiveGauche", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::batch10_towers::marriottRiveGauche(mb, p.built); }},
    {"versaillesGrandTrianon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::versaillesGrandTrianon(mb, p.built); }},
    {"coeurDefense", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::coeurDefense(mb, p.built); }},
    {"engieT1", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::engieT1(mb, p.built); }},
    {"cb21", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::cb21(mb, p.built); }},
    {"avrayEglise", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::avrayEglise(mb, p.built); }},
    {"tourD2", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::tourD2(mb, p.built); }},
    {"austerlitzCap", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::austerlitzCap(mb, p.built); }},
    {"terrePlein", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::terrePlein(mb, p.built); }},
    {"saintSulpice", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::saintSulpice(mb, p.built); }},
    {"oratoireDuLouvre", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::oratoireDuLouvre(mb, p.built); }},
    {"egliseAmericaine", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseAmericaine(mb, p.built); }},
    {"baptisteLille", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::baptisteLille(mb, p.built); }},
    {"christuskirche", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::christuskirche(mb, p.built); }},
    {"egliseBethanie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseBethanie(mb, p.built); }},
    {"egliseAscension", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseAscension(mb, p.built); }},
    {"egliseAdventisteBineau", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::egliseAdventisteBineau(mb, p.built); }},
    {"galeriesLafayette", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::galeriesLafayette(mb, p.built); }},
    {"bourseCommerce", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bourseCommerce(mb, p.built); }},
    {"luxembourgPalace", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::luxembourgPalace(mb, p.built); }},
    {"pantheonFull", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::pantheonFull(mb, p.built); }},
    {"palaceOfFineArts_3301_lyon", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::sfrich1::palaceOfFineArtsRich(mb, p.built); }},
    {"palacePeristyle", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::palacePeristyle(mb, p.built); }},
    {"palaceHall", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::palaceHall(mb, p.built); }},
    {"cityHall", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::sfrich1::cityHallRich(mb, p.built); }},
    {"deYoungMuseum", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::deYoungMuseum(mb, p.built); }},
    {"columbusTower_916_kearny", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::columbusTower_916_kearny(mb, p.built); }},
    {"sacreCoeurFull", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::rich1::sacreCoeurRich(mb, p.built); }},
    {"conservatoryGlasshouse", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::conservatoryGlasshouse(mb, p.built); }},
    {"legionOfHonor", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::legionOfHonor(mb, p.built); }},
    {"alcatrazCellhouse", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::alcatrazCellhouse(mb, p.built); }},
    {"missionDoloresBasilica", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::missionDoloresBasilica(mb, p.built); }},
    {"notreDameFull", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::notreDameFull(mb, p.built); }},
    {"palaisGarnier", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::palaisGarnier(mb, p.built); }},
    {"arcDeTriomphe", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::arcDeTriomphe(mb, p.built); }},
    {"petitPalais", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::petitPalais(mb, p.built); }},
    {"carrouselArch", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::carrouselArch(mb, p.built); }},
    {"porteSaintDenis", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::porteSaintDenis(mb, p.built); }},
    {"porteSaintMartin", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::porteSaintMartin(mb, p.built); }},
    {"grandPalais", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::grandPalais(mb, p.built); }},
    {"museeOrsay", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::museeOrsay(mb, p.built); }},
    {"invalides", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::invalides(mb, p.built); }},
    {"conciergerie", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::conciergerie(mb); }},
    {"invalidesDome", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::invalidesDome(mb); }},
    {"moulinRouge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::moulinRouge(mb, p.built); }},
    {"operaBastille", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::operaBastille(mb, p.built); }},
    {"goldenGateBridgeNear", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::goldenGateBridgeNear(mb, p.built); }},
    {"bayBridgeNear", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bayBridgeNear(mb, p.built); }},
    {"bayBridge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::bayBridge(mb, p.built); }},
    {"goldenGateBridge", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::goldenGateBridge(mb, p.built); }},  // golden-gate.ts:250 the FAR level: the skyline stand-in (skyline_port.cpp)
    {"sutroTower", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::sutroTower(mb, &p.built); }},  // sutro-tower.ts:49 the FAR level: the skyline stand-in (skyline_port.cpp)
    {"saintEustache", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)p; (void)in; geo::saintEustache(mb, p.built); }},
    {"wallFountain", nullptr},  // special-cased in build(): kit {kind, p} (paris_lmf5_wall_fountain.hpp)
    {"parisCivic", nullptr},  // special-cased in build(): kit args, timing
    {"parisRecipe", nullptr},  // special-cased in build(): kit JSON (paris_lmf8.hpp)
    {"cloudStatues", [](geo::MeshBuilder& mb, const geo::Placement& p, const Input& in) { (void)in; geo::lmf8::cloudStatues(mb, p.built); }},
  };
  return T;
}
static std::vector<geo::PartLike> partLikes(const std::vector<Part>& parts) {
  std::vector<geo::PartLike> ps;
  for (const Part& q : parts) { geo::PartLike l; l.ring = q.ring; if (!std::isnan(q.height)) l.height = q.height; if (!std::isnan(q.minHeight)) l.minHeight = q.minHeight; ps.push_back(std::move(l)); }
  return ps;
}
bool partsOutline(const std::vector<Part>& parts, std::vector<double>& ring) {
  const auto r = geo::partsOutline(partLikes(parts));
  if (!r) return false;
  ring.clear(); for (const geo::P2& q : *r) { ring.push_back(q.x); ring.push_back(q.z); }
  return true;
}
bool partsUnion(const std::vector<Part>& parts, std::vector<double>& hull, double& height) {  // landmarks.ts:826 (placement.hpp partsUnion)
  const auto u = geo::partsUnion(partLikes(parts));
  if (!u) return false;
  hull.clear(); for (const geo::P2& q : u->hull) { hull.push_back(q.x); hull.push_back(q.z); }
  height = u->height;
  return true;
}
bool isPorted(const std::string& name) { return table().count(name) != 0 || geo::villette_has(name) || geo::sf_recipe_rows::has(name) || geo::sf_facade_rows::has(name) || geo::tower_rows::has(name) || geo::lmq21::has(name) || geo::lma22::has(name) || geo::lmg22::has(name) || geo::lmr21::has(name) || geo::lmpc::has(name) || geo::lmt3_dispatch::has(name) || geo::lmt4::has(name) || geo::lmt6_dispatch::has(name) || geo::lmt14_dispatch::has(name) || geo::lmt15::has(name) || geo::sf_lmt17::has(name) || geo::lmf5::has(name) || geo::lmt8::has(name) || geo::lmt12::has(name) || geo::lmt12b::has(name) || geo::lmt18::has(name) || geo::lmt19::has(name) || geo::lmt2_dispatch::has(name) || geo::lmt9_dispatch::has(name) || geo::lmt1::has(name) || geo::lmt10_dispatch::has(name) || geo::lmt16_dispatch::has(name) || geo::lmt22::has(name) || geo::spb::has(name) || geo::spc::has(name) || geo::lmt32::has(name) || geo::spa::has(name) || geo::lmt23::has(name) || geo::sf_piers_ts::has(name) || geo::sf_batch_1006::has(name) || geo::sf_painted_ladies_ts::has(name) || geo::sf_church_ts::has(name) || geo::sf_market_fidi_rest_ts::has(name) || geo::sf_pier39_ts::has(name) || geo::sf_wharf_shops_ts::has(name) || geo::sf_wharf_carnival_ts::has(name) || geo::sf_wharf_landside_ts::has(name) || geo::sf_small_b4_ts::has(name) || geo::sf_towers_extra_ts::has(name) || geo::sf_foundry_ag_ts::has(name) || geo::sf_prominent_ts::has(name) || geo::sf_harrison_wf_rows_ts::has(name) || geo::sf_market_upper_rows_ts::has(name) || geo::sf_market_west_rows_ts::has(name) || geo::sf_embarcadero_south_rows_ts::has(name) || geo::sf_hospitals_rows_ts::has(name) || geo::sf_union_square_rows_ts::has(name) || geo::sf_union_square_ts::has(name) || geo::sf_market_east_ts::has(name) || geo::sf_pier39_style_ts::has(name) || geo::sf_downtown_t4_ts::has(name) || geo::sf_churches_5_ts::has(name) || geo::sf_civic_6_ts::has(name) || geo::sf_kit_churches_ts::has(name) || geo::sf_ring_tower_ts::has(name) || geo::sf_speaker_towers_ts::has(name) || geo::sf_bart_plazas_ts::has(name) || geo::sf_classical_column_ts::has(name) || geo::sf_b6_ts::has(name) || geo::sf_flower_gardens_ts::has(name) || geo::sf_s21::has(name) || geo::sf_s21::has(name) || geo::lmt7::has(name) || geo::lmt5::has(name) || geo::lmsc_windmills::has(name) || geo::lmt13::has(name) || geo::lmt20::has(name) || geo::lmt21::has(name) || geo::lmt25::has(name) || geo::lmt27::has(name) || geo::lmt28::has(name) || geo::lmt29::has(name) || geo::lmt30::has(name) || geo::lmt31::has(name) || geo::lmf4::has(name) || geo::lmf6::has(name) || geo::lmf11::has(name); }  // + SF recipe and facade rows (generated)

static bool buildInner(const Input& in, const HeightAt& h, Output& out);
/** the builders that are not in table(): each family knows its own names; false: nobody's */
static bool buildFamily(const Input& in, const geo::Placement& p, geo::MeshBuilder& mb) {
  return geo::villette_build(in.proc, mb, p.built) || geo::sf_recipe_rows::build(in.proc, mb, p.built) ||
         geo::sf_facade_rows::build(in.proc, mb, p.built) || geo::tower_rows::build(in.proc, mb, p.built) ||
         geo::lmq21::build(in.proc, mb, p.built) || geo::lma22::build(in.proc, mb, p.built) || geo::lmg22::build(in.proc, mb, p.built) ||
         geo::lmr21::build(in.proc, mb, p.built) || geo::lmpc::build(in.proc, mb, p.built) || geo::lmt3_dispatch::build(in.proc, mb, p.built) ||
         geo::lmt4::build(in.proc, mb, p.built) || geo::lmt6_dispatch::build(in.proc, mb, p.built) ||
         geo::lmt14_dispatch::build(in.proc, mb, p.built) || geo::lmt15::build(in.proc, mb, p.built) || geo::sf_lmt17::build(in.proc, mb, p.built) ||
         geo::lmf5::build(in.proc, mb, p.built) || geo::lmt8::build(in.proc, mb, p.built) || geo::lmt12::build(in.proc, mb, p.built) ||
         geo::lmt12b::build(in.proc, mb, p.built) || geo::lmt18::build(in.proc, mb, p.built) || geo::lmt19::build(in.proc, mb, p.built) ||
         geo::lmt2_dispatch::build(in.proc, mb, p.built) || geo::lmt9_dispatch::build(in.proc, mb, p.built) ||
         geo::lmt1::build(in.proc, mb, p.built) || geo::lmt10_dispatch::build(in.proc, mb, p.built) ||
         geo::lmt16_dispatch::build(in.proc, mb, p.built) || geo::lmt22::build(in.proc, mb, p.built) || geo::spb::build(in.proc, mb, p.built) ||
         geo::spc::build(in.proc, mb, p.built) || geo::lmt32::build(in.proc, mb, p.built) || geo::spa::build(in.proc, mb, p.built) ||
         geo::lmt23::build(in.proc, mb, p.built) || geo::sf_piers_ts::build(in.proc, mb, p.built) ||
         geo::sf_batch_1006::build(in.proc, mb, p.built) || geo::sf_painted_ladies_ts::build(in.proc, mb, p.built) ||
         geo::sf_church_ts::build(in.proc, mb, p.built) || geo::sf_market_fidi_rest_ts::build(in.proc, mb, p.built) ||
         geo::sf_pier39_ts::build(in.proc, mb, p.built) || geo::sf_wharf_shops_ts::build(in.proc, mb, p.built) ||
         geo::sf_wharf_carnival_ts::build(in.proc, mb, p.built) || geo::sf_wharf_landside_ts::build(in.proc, mb, p.built) ||
         geo::sf_small_b4_ts::build(in.proc, mb, p.built) || geo::sf_towers_extra_ts::build(in.proc, mb, p.built) ||
         geo::sf_foundry_ag_ts::build(in.proc, mb, p.built) || geo::sf_prominent_ts::build(in.proc, mb, p.built) ||
         geo::sf_harrison_wf_rows_ts::build(in.proc, mb, p.built) || geo::sf_market_upper_rows_ts::build(in.proc, mb, p.built) ||
         geo::sf_market_west_rows_ts::build(in.proc, mb, p.built) || geo::sf_embarcadero_south_rows_ts::build(in.proc, mb, p.built) ||
         geo::sf_hospitals_rows_ts::build(in.proc, mb, p.built) || geo::sf_union_square_rows_ts::build(in.proc, mb, p.built) ||
         geo::sf_union_square_ts::build(in.proc, mb, p.built) || geo::sf_market_east_ts::build(in.proc, mb, p.built) ||
         geo::sf_pier39_style_ts::build(in.proc, mb, p.built) || geo::sf_downtown_t4_ts::build(in.proc, mb, p.built) ||
         geo::sf_churches_5_ts::build(in.proc, mb, p.built) || geo::sf_civic_6_ts::build(in.proc, mb, p.built) ||
         geo::sf_kit_churches_ts::build(in.proc, mb, p.built) || geo::sf_ring_tower_ts::build(in.proc, mb, p.built) ||
         geo::sf_speaker_towers_ts::build(in.proc, mb, p.built) || geo::sf_bart_plazas_ts::build(in.proc, mb, p.built) ||
         geo::sf_classical_column_ts::build(in.proc, mb, p.built) || geo::sf_b6_ts::build(in.proc, mb, p.built) ||
         geo::sf_flower_gardens_ts::build(in.proc, mb, p.built) || geo::sf_s21::build(in.proc, mb, p.built) ||
                  geo::lmt7::build(in.proc, mb, p.built) || geo::lmt5::build(in.proc, mb, p.built) || geo::lmsc_windmills::build(in.proc, mb, p.built) ||
         geo::lmt13::build(in.proc, mb, p.built) || geo::lmt20::build(in.proc, mb, p.built) || geo::lmt21::build(in.proc, mb, p.built) ||
         geo::lmt25::build(in.proc, mb, p.built) || geo::lmt27::build(in.proc, mb, p.built) || geo::lmt28::build(in.proc, mb, p.built) ||
         geo::lmt29::build(in.proc, mb, p.built) || geo::lmt30::build(in.proc, mb, p.built) || geo::lmt31::build(in.proc, mb, p.built) ||
         geo::lmf4::build(in.proc, mb, p.built) || geo::lmf6::build(in.proc, mb, p.built) || geo::lmf11::build(in.proc, mb, p.built);
}
// landmarks.ts:1269 a skyline stand-in: PROCEDURAL[s.procedural] built bare with { hx: s.hx ?? 20, hz: s.hz ?? 20, height: s.heightM }
bool buildSkyline(const std::string& proc, double hx, double hz, double height, StairOut& out) {
  const auto it = table().find(proc);
  if (it != table().end() && !it->second) return false;
  geo::Placement p{}; p.built.hx = hx; p.built.hz = hz; p.built.height = height; p.fit = p.built; p.scale = 1;
  Input in; in.proc = proc;
  geo::MeshBuilder mb;
  try { if (it != table().end()) it->second(mb, p, in); else if (!buildFamily(in, p, mb)) return false; } catch (const std::exception&) { return false; }  // landmarks.ts: a thrown build draws nothing
  out.positions = std::move(mb.positions); out.normals = std::move(mb.normals); out.uvs = std::move(mb.uvs); out.colors = std::move(mb.colors); out.indices = std::move(mb.indices);
  return !out.indices.empty();
}
bool build(const Input& in, const HeightAt& h, Output& out) {  // GP_LMLOG: every build, its triangles or the exception it threw
  static const bool log = std::getenv("GP_LMLOG") != nullptr;
  if (!log) return buildInner(in, h, out);
  try { const bool ok = buildInner(in, h, out); std::fprintf(stderr, "[lmlog] build %s ok=%d tris=%zu\n", in.proc.c_str(), (int)ok, out.indices.size() / 3); return ok; }
  catch (const std::exception& e) { std::fprintf(stderr, "[lmlog] build %s threw %s\n", in.proc.c_str(), e.what()); throw; }
}
static bool buildInner(const Input& in, const HeightAt& h, Output& out) {
  geo::painted_water::ON = true;
  const geo::Placement p = place(in, h);
  geo::painted_water::GROUND = [&h, p](double px, double pz) { const double c = std::cos(p.rotation), s = std::sin(p.rotation); return (h(p.cx + p.ox + (px * c + pz * s) * p.scale, p.cz + p.oz + (-px * s + pz * c) * p.scale) - p.y) / p.scale; };
  static const bool ownBoats = [] { const char* v = std::getenv("GP_BOXBOATS"); return !(v && *v && std::string(v) != "0"); }(); geo::harbour::Catch berths(ownBoats);   // a harbour's boats: boats_own.h
  geo::MeshBuilder mb;
  auto close = std::make_shared<geo::MeshBuilder>(); struct Near { geo::MeshBuilder* was; explicit Near(geo::MeshBuilder* m) : was(geo::walks::LM_NEAR) { geo::walks::LM_NEAR = m; } ~Near() { geo::walks::LM_NEAR = was; } } nearOn(in.drape ? nullptr : close.get());
  struct Off { ~Off() { geo::TOWER_GROUND = nullptr; } } off; geo::TOWER_GROUND = [&](double x, double z) { const geo::V3 w = geo::worldPosition(p, x, 0, z); return (h(w[0], w[2]) - w[1]) / p.scale; };
  const auto it = table().find(in.proc);
  if (it == table().end()) {
    try { if (in.haussmann && in.proc == "notreDameDesVictoires") geo::paris_audit::notreDameDesVictoires(mb, p.built);  // else SF's church (lmf5)
      else if (!buildFamily(in, p, mb)) return false; }
    catch (const std::exception&) { return false; }  // SF recipe/facade rows (runtime/tools/gen-*-rows.ts); a thrown build draws nothing, as the TS loader catches it
  }
  else if (it->second) {
    it->second(mb, p, in);
  }
  else if (in.proc == "wallFountain") {
    std::string kind = "niche"; double pv = 1;
    if (!in.kitJson.empty()) { const geo::Json k = geo::Json::parse(in.kitJson); if (k.type == geo::Json::Obj) { if (k.has("kind") && k["kind"].type == geo::Json::Str) kind = k["kind"].s; if (k.has("p") && k["p"].type == geo::Json::Num) pv = k["p"].n; } }
    try { geo::lmf5_wf::wallFountain(mb, p.built, kind, pv); } catch (const std::exception&) { return false; }
  }
  else if (in.proc == "parisRecipe") {
    try { if (!in.kitJson.empty()) { const geo::Json k = geo::Json::parse(in.kitJson); geo::lmf8::parisRecipe(mb, p.built, k.type == geo::Json::Obj ? &k : nullptr); } else geo::lmf8::parisRecipe(mb, p.built, nullptr); } catch (const std::exception&) { return false; }
  }
  else if (in.proc == "parisCivic") {
    const auto t0 = std::chrono::steady_clock::now();
    try {
      if (!in.kitJson.empty()) { const geo::KitArgs ka = geo::kitArgsFromJson(geo::Json::parse(in.kitJson)); geo::parisCivic(mb, p.built, &ka); }
      else geo::parisCivic(mb, p.built);  // facade() throws on an empty storey count: that entry draws nothing, as the TS's thrown build is caught by the loader
    } catch (const std::exception&) { g_civicFailed++; return false; }
    const long nb = ++g_civicBuilt;
    g_civicNs += std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count();
    if (nb % 100 == 0 || nb <= 2) std::fprintf(stderr, "[parisCivic] built %ld, failed %ld, %.3f ms/entry\n", nb, g_civicFailed.load(), g_civicNs.load() / 1e6 / nb);
  }
  else return false;
  if (!berths.got.empty()) {
    for (auto& b : berths.got) { const geo::V3 w = geo::worldPosition(p, b.x, 0, b.z); b.x = w[0]; b.z = w[2]; b.angle += p.rotation; if (in.proc == "sausalitoHouseboatDocks") for (int k = -1; k <= 1; k++) b.ground = std::max(b.ground, (double)h(b.x + std::sin(b.angle) * b.L * .4 * k, b.z + std::cos(b.angle) * b.L * .4 * k)); }
    geo::harbour::give(in.proc + "@" + std::to_string(std::lround(p.cx + p.ox)) + "," + std::to_string(std::lround(p.cz + p.oz)), std::move(berths.got));
  }
  const auto over = [&](double x, double z) { const geo::V3 w = geo::worldPosition(p, x, 0, z); return (h(w[0], w[2]) - p.y) / p.scale; }; const std::function<bool(double, double)> wheels = geo::apart::ROAD ? std::function<bool(double, double)>([&](double x, double z) { const geo::V3 w = geo::worldPosition(p, x, 0, z); return geo::apart::ROAD(w[0], w[2]); }) : std::function<bool(double, double)>(); const bool whole = geo::LM_CUTS.empty(); static const bool flog = std::getenv("GP_FLICKERLOG") != nullptr;
  { const auto t0 = std::chrono::steady_clock::now(); const double paved = in.drape ? 0 : geo::apart::settleGround(mb, over, wheels, whole); const geo::apart::Count c = geo::apart::settleModel(mb, !whole); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();   // no two faces in one place, and its paving over the street's (geo/apart.hpp)
    if (flog) { geo::apart::Count a; std::vector<geo::apart::Face> F; geo::apart::SPENT = -1e18; geo::apart::fights({&mb}, F, a); std::fprintf(stderr, "FLICKER\t%s\t%.2f\t%ld\t%.2f\t%ld\t%ld\t%ld\t%.1f\t%.1f\t%zu\t%.1f,%.1f,%.1f\t%.0f\n", in.proc.c_str(), c.fights, c.pairs, a.fights, a.pairs, c.gone, c.moved, paved, ms, mb.indices.size() / 3, a.at[0], a.at[1], a.at[2], c.looks); } }
  geo::finishLandmark(in.proc, mb);   // what the famous ones are made of (geo/landmarks/finish.hpp)
  { const geo::wallwork::Count c = geo::reliefLandmark(in.proc, mb); static const bool log = std::getenv("GP_RELIEFLOG") != nullptr; if (log && c.panes) std::fprintf(stderr, "RELIEF\t%s\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%ld\t%zu\n", in.proc.c_str(), c.panes, c.framed, c.own, c.nowall, c.strings, c.dentils, c.pipes, mb.indices.size() / 3); }   // window surrounds, string courses, pipes: thin carriers the shader carves (geo/landmarks/relief.hpp)
  geo::apart::settleCarriers(mb, !whole);
  geo::finishWear(in.proc, mb);
  geo::landmarkSides(mb);   // a face wound the wrong way is seen from its front too
  const double cr = std::cos(p.rotation), sr = std::sin(p.rotation);
  if (in.drape) {  // landmarks.ts:1768 DRAPED: split to DRAPE_EDGE m (coplanar.ts subdivideLong), then every vertex lifted by the ground under it, relative to the placement's y
    subdivideLong(mb, DRAPE_EDGE);
    const HeightAt& g = in.drapeRaw && in.rawHeight ? in.rawHeight : h;
    for (size_t i = 0; i + 2 < mb.positions.size(); i += 3) {
      const double px = mb.positions[i], pz = mb.positions[i + 2];
      const double wx = p.cx + p.ox + (px * cr + pz * sr) * p.scale, wz = p.cz + p.oz + (-px * sr + pz * cr) * p.scale;
      mb.positions[i + 1] += (g(wx, wz) - p.y) / p.scale;
    }
    const double paved = geo::apart::settleGround(mb, over, wheels, whole); if (flog) std::fprintf(stderr, "FLICKERDRAPE\t%s\t%.1f\n", in.proc.c_str(), paved);
    geo::painted_water::drape(mb, [&](double px, double pz) { return (g(p.cx + p.ox + (px * cr + pz * sr) * p.scale, p.cz + p.oz + (-px * sr + pz * cr) * p.scale) - p.y) / p.scale; });
  }
  { const int made = geo::painted_water::wet(in.proc) ? geo::painted_water::toPools(mb) : 0; if (made > 0) geo::fountain_dress::dress(mb, in.proc, (size_t)made);   // basins lidded with paint become water (geo/painted_water.hpp)
    static const bool log = std::getenv("GP_LMWATERLOG") != nullptr; if (log && made) std::fprintf(stderr, "[painted water] %s: %d faces (%.2f %.2f %.2f), draped=%d, foot %.2f, ground there %.2f\n", in.proc.c_str(), made, mb.water.back().colour[0] / geo::painted_water::DEEP, mb.water.back().colour[1] / geo::painted_water::DEEP, mb.water.back().colour[2] / geo::painted_water::DEEP, (int)in.drape, p.y, h(p.cx + p.ox, p.cz + p.oz)); }
  out.positions = mb.positions; out.normals = mb.normals; out.uvs = mb.uvs; out.colors = mb.colors; out.indices = mb.indices;
  for (size_t i = 0; i + 2 < mb.positions.size(); i += 3) {
    const geo::V3 w = geo::worldPosition(p, mb.positions[i], mb.positions[i + 1], mb.positions[i + 2]);
    out.positions[i] = w[0]; out.positions[i + 1] = w[1]; out.positions[i + 2] = w[2];
    const double nx = mb.normals[i], nz = mb.normals[i + 2];
    out.normals[i] = nx * cr + nz * sr; out.normals[i + 2] = -nx * sr + nz * cr;
  }
  if (!close->indices.empty()) {
    for (size_t i = 0; i + 2 < close->positions.size(); i += 3) { const geo::V3 w = geo::worldPosition(p, close->positions[i], close->positions[i + 1], close->positions[i + 2]); const double nx = close->normals[i], nz = close->normals[i + 2];
      for (size_t a = 0; a < 3; a++) close->positions[i + a] = w[a]; close->normals[i] = nx * cr + nz * sr; close->normals[i + 2] = -nx * sr + nz * cr; }
    out.close = close;
  }
  for (const geo::fine::Mark& k : geo::fine::take(mb)) { const geo::V3 w = geo::worldPosition(p, k.x, k.y, k.z); out.fine.insert(out.fine.end(), {(double)k.kind, w[0], in.drape ? h(w[0], w[2]) + k.y * p.scale : k.y == 0 && h(w[0], w[2]) < w[1] + 1.5 ? std::max(w[1], h(w[0], w[2])) : w[1], w[2], k.yaw + p.rotation, k.a[0], k.a[1], k.a[2], k.b[0], k.b[1], k.b[2], k.tall, k.wide}); }   // furniture_port.h
  for (const geo::ClockReq& k : mb.clocks) {  // landmarks.ts:1854: the hands are parented to the placed model (its turn, its scale)
    const geo::V3 w = geo::worldPosition(p, k.x, k.y, k.z);
    out.clocks.insert(out.clocks.end(), {w[0], w[1], w[2], k.nx * cr + k.nz * sr, -k.nx * sr + k.nz * cr, k.r * p.scale, k.hasHands ? 1.0 : 0.0, k.hands[0], k.hands[1], k.hands[2]});
  }
  for (size_t k = 0; k < mb.rotors.size(); k++) {  // landmarks.ts:1855 rotors.ts raise: parented to the placed model (its place, turn and scale)
    const geo::Rotor& r = mb.rotors[k];
    Output::Rotor o; o.positions = r.mb->positions; o.normals = r.mb->normals; o.uvs = r.mb->uvs; o.colors = r.mb->colors; o.indices = r.mb->indices;
    const geo::V3 w = geo::worldPosition(p, r.x, r.y, r.z);
    o.pivot[0] = w[0]; o.pivot[1] = w[1]; o.pivot[2] = w[2]; o.rotation = p.rotation; o.scale = p.scale;
    o.axis[0] = r.nx; o.axis[1] = r.ny; o.axis[2] = r.nz; o.rpm = r.rpm; o.k = (int)k;
    if (!o.indices.empty()) out.rotors.push_back(std::move(o));
  }
  for (const std::vector<geo::P2>& g : mb.grounds) {  // landmarks.ts:1828 onGround: the same turn and scale as the mesh
    std::vector<double> w; for (const geo::P2& q : g) { const geo::V3 v = geo::worldPosition(p, q.x, 0, q.z); w.push_back(v[0]); w.push_back(v[2]); }
    if (w.size() >= 6) out.grounds.push_back(std::move(w));
  }
  for (const geo::DeckReq& d : mb.decks) {  // landmarks.ts:1813
    Output::Deck o;
    for (const geo::P2& q : d.ring) { const geo::V3 v = geo::worldPosition(p, q.x, d.y, q.z); o.ring.push_back(v[0]); o.ring.push_back(v[2]); o.y = v[1]; }
    o.hasKeepOff = d.hasKeepOff; if (d.hasKeepOff) o.keepOff = d.keepOff;
    o.trees = !(d.hasTrees && !d.trees); o.shrubs = !(d.hasShrubs && !d.shrubs);
    o.spacing = d.hasSpacing && d.spacing != 0 ? d.spacing * p.scale : 0;
    o.hasForm = d.hasForm; o.form = d.form; o.formH[0] = d.formH[0]; o.formH[1] = d.formH[1];
    if (o.ring.size() >= 6) out.decks.push_back(std::move(o));
  }
  for (const geo::water::Feature& f : mb.water) {  // landmarks.ts:1856 raised parented to the placed model: kept in its own frame, with the placement
    Output::Water o; o.kind = (int)f.kind; o.hasLand = f.hasLand; o.land = f.land; o.width = f.width; o.spread = f.spread; o.out = f.out; o.drop = f.drop; o.y = f.y; o.r = f.r;
    for (int i = 0; i < 3; i++) { o.at[i] = f.at[i]; o.v[i] = f.v[i]; o.a[i] = f.a[i]; o.b[i] = f.b[i]; o.colour[i] = f.colour[i]; }
    for (const geo::water::XZp& q : f.ring) { o.ring.push_back(q.x); o.ring.push_back(q.z); o.ringUp.push_back(q.dy); }
    out.water.push_back(std::move(o));
  }
  { const geo::V3 o = geo::worldPosition(p, 0, 0, 0); out.waterAt[0] = o[0]; out.waterAt[1] = o[1]; out.waterAt[2] = o[2]; out.waterAt[3] = p.rotation; out.waterAt[4] = p.scale; }  // the model origin, placed like a vertex (as the rotor pivot)
  for (const geo::PlacedSign& q : mb.signs) {  // landmarks.ts:1852 raiseSigns: parented to the placed model, so placed like a vertex, turned with it
    const geo::SignSpec& sp = q.spec;
    Output::Sign o; o.type = sp.type; o.text = sp.text; o.face = sp.face; o.weight = sp.weight; o.lit = sp.lit; o.model = sp.model; o.h = sp.h;
    const geo::V3 w = geo::worldPosition(p, q.x, q.y, q.z);
    o.x = w[0]; o.y = w[1]; o.z = w[2]; o.heading = q.heading + p.rotation; o.scale = p.scale;  // (the face's normal (sin h, cos h) turned as the normals are: heading + rotation)
    if (sp.colour) { o.hasColour = true; for (int i = 0; i < 3; i++) o.colour[i] = (*sp.colour)[i]; }
    if (sp.panel) { o.hasPanel = true; for (int i = 0; i < 3; i++) o.panel[i] = (*sp.panel)[i]; }
    if (sp.halo) { o.hasHalo = true; for (int i = 0; i < 3; i++) o.halo[i] = (*sp.halo)[i]; }
    if (sp.standoff) { o.hasStandoff = true; o.standoff = *sp.standoff; }
    if (sp.w) { o.hasW = true; o.w = *sp.w; }
    if (sp.tracking) { o.hasTracking = true; o.tracking = *sp.tracking; }
    o.italic = sp.italic && *sp.italic; o.vertical = sp.vertical && *sp.vertical; o.twoSided = sp.twoSided && *sp.twoSided;
    o.hasRing = sp.hasRing; if (sp.ringBelow) { o.hasBelow = true; o.below = *sp.ringBelow; }
    if (!std::getenv("GP_NOLMSIGNS")) out.signs.push_back(std::move(o));
  }
  { const size_t n = geo::shop_glass::behind(mb, in.proc); static const bool say = std::getenv("GP_DEBUG") != nullptr; if (say && geo::shop_glass::kinds().count(in.proc)) std::fprintf(stderr, "[lmrooms] %s %zu\n", in.proc.c_str(), n); }   // rooms behind its shop glass
  for (const geo::ShopPane& q : mb.shopPanes) {
    const geo::V3 a = geo::worldPosition(p, q.ax, q.y, q.az), b = geo::worldPosition(p, q.bx, q.y, q.bz), n = geo::worldPosition(p, q.ax + q.nx, q.y, q.az + q.nz);
    const double L = std::max(1e-9, std::hypot(n[0] - a[0], n[2] - a[2]));
    Output::Pane o; for (int i = 0; i < 3; i++) { o.a[i] = a[i]; o.b[i] = b[i]; } o.h = q.h * p.scale; o.n[0] = (n[0] - a[0]) / L; o.n[1] = (n[2] - a[2]) / L; o.foot = a[1] - (q.y - q.foot) * p.scale; o.top = a[1] + (std::max(q.top, q.y + q.h) - q.y) * p.scale; o.kind = q.kind; o.seed = q.seed + q.ax * 7;
    o.name = q.name; out.shopPanes.push_back(std::move(o));
  }
  for (const geo::PlantReq& q : mb.plants) {  // landmarks.ts:1820
    Output::Plant o; o.x = p.cx + p.ox + (q.x * cr + q.z * sr) * p.scale; o.z = p.cz + p.oz + (-q.x * sr + q.z * cr) * p.scale;
    o.species = q.species; o.h = q.h * p.scale; o.spin = q.spin - p.rotation; o.hasDy = q.hasDy; o.dy = q.dy * p.scale;
    out.plants.push_back(std::move(o));
  }
  out.cx = p.cx + p.ox; out.cz = p.cz + p.oz;
  out.y = p.y; out.rotation = p.rotation;
  if (in.keepLocal) out.local = mb.positions;
  for (size_t i = 1; i < mb.positions.size(); i += 3) out.modelH = std::max(out.modelH, mb.positions[i]);  // landmarks.ts:1018 modelHeight
  for (const geo::P2& q : p.under) { out.under.push_back(q.x); out.under.push_back(q.z); }
  if (!mb.positions.empty()) {  // landmarks.ts:1836-1848 (local box of the written vertices; cosR / sinR are the placement's turn)
    double lx0 = INFINITY, lx1 = -INFINITY, lz0 = INFINITY, lz1 = -INFINITY, ly0 = INFINITY, ly1 = -INFINITY;
    for (size_t i = 0; i + 2 < mb.positions.size(); i += 3) {
      lx0 = std::min(lx0, mb.positions[i]); lx1 = std::max(lx1, mb.positions[i]);
      ly0 = std::min(ly0, mb.positions[i + 1]); ly1 = std::max(ly1, mb.positions[i + 1]);
      lz0 = std::min(lz0, mb.positions[i + 2]); lz1 = std::max(lz1, mb.positions[i + 2]);
    }
    const double box[4][2] = {{lx0, lz0}, {lx1, lz0}, {lx1, lz1}, {lx0, lz1}};
    for (int k = 0; k < 4; k++) {
      out.cover[k * 2] = p.cx + p.ox + (box[k][0] * cr + box[k][1] * sr) * p.scale;
      out.cover[k * 2 + 1] = p.cz + p.oz + (-box[k][0] * sr + box[k][1] * cr) * p.scale;
    }
    out.coverY0 = p.y + ly0 * p.scale; out.coverY1 = p.y + ly1 * p.scale; out.hasCover = true;
  }
  return !mb.indices.empty();
}
}  // namespace lmk
