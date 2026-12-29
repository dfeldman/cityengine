#include <sstream>
#include <set>
// Compares geo:: landmark kit, columns, ring helpers, fit/placement math and five builders with port/golden/landmarks.ts.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/landmarks_test.cpp -o port/build/landmarks_test && port/build/landmarks_test [golden.jsonl]
// Streams compared in order, floats within EPS (1e-9), indices exact. Prints the first FAIL_SHOW mismatches, a per-kind tally
// and `N cases, F failed`; exit 1 on failure.
#include <cstdio>
#include <fstream>
#include <map>
#include "compare.hpp"
#include "landmarks/kit.hpp"
#include "landmarks/parts.hpp"
#include "landmarks/placement.hpp"
#include "landmarks/sf_coit_tower.hpp"
#include "landmarks/sf_golden_hydrant.hpp"
#include "landmarks/paris_colonne_vendome.hpp"
#include "landmarks/paris_tour_saint_jacques.hpp"
#include "landmarks/paris_flamel_house.hpp"
#include "landmarks/paris_batch8_highrises.hpp"
#include "landmarks/paris_batch3_towers.hpp"
#include "landmarks/paris_lmq21.hpp"
#include "landmarks/paris_lma22.hpp"
#include "landmarks/paris_lmg22.hpp"
#include "landmarks/sf_lmt2.hpp"
#include "landmarks/sf_lmt9.hpp"
#include "landmarks/sf_lmt1.hpp"
#include "landmarks/sf_lmsc_windmills.hpp"
#include "landmarks/sf_lmt10.hpp"
#include "landmarks/paris_lmr21.hpp"
#include "landmarks/lmpc.hpp"
#include "landmarks/paris_lmt7.hpp"
#include "landmarks/paris_lmt4.hpp"
#include "landmarks/paris_lmt8.hpp"
#include "landmarks/paris_lmt12.hpp"
#include "landmarks/paris_lmt12b.hpp"
#include "landmarks/paris_lmt3.hpp"
#include "landmarks/paris_lmt6.hpp"
#include "landmarks/paris_batch12_buildings.hpp"
#include "landmarks/paris_batch11_buildings.hpp"
#include "landmarks/paris_batch9_photo_towers.hpp"
#include "landmarks/paris_batch9_towers.hpp"
#include "landmarks/paris_fetes.hpp"
#include "landmarks/paris_batch10_towers.hpp"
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
#include "landmarks/paris_worship_c.hpp"
#include "landmarks/paris_worship_d.hpp"
#include "landmarks/paris_worship_f.hpp"
#include "landmarks/paris_worship_b.hpp"
#include "landmarks/paris_worship_g.hpp"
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
#include "landmarks/sf_tower_rows.hpp"
#include "landmarks/sf_piers.hpp"
#include "landmarks/sf_batch_1006.hpp"
#include "landmarks/sf_painted_ladies.hpp"
#include "landmarks/sf_church.hpp"
#include "landmarks/sf_market_fidi_rest.hpp"
#include "landmarks/sf_pier39.hpp"
#include "landmarks/sf_wharf_shops.hpp"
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
#include "landmarks/sf_lmt16.hpp"
#include "landmarks/sf_lmt22.hpp"
#include "landmarks/sf_showpieces_b.hpp"
#include "landmarks/sf_showpieces_c.hpp"
#include "landmarks/paris_lmt32.hpp"
#include "landmarks/sf_showpieces_a.hpp"
#include "landmarks/sf_lmt23.hpp"
#include "landmarks/sf_lmt5.hpp"
#include "landmarks/sf_s21.hpp"
#include "landmarks/paris_tower_rows.hpp"
#include "landmarks/paris_d3_rows.hpp"
#include "landmarks/paris_trianon.hpp"
#include "landmarks/paris_audit_evolution.hpp"
#include "landmarks/paris_versailles_road.hpp"
#include "landmarks/paris_templeTeoChew.hpp"
#include "landmarks/paris_templeAmour.hpp"
#include "landmarks/paris_centreEuropeenJudaisme.hpp"
#include "landmarks/paris_centreCulturelMusulman.hpp"
#include "landmarks/paris_synagogueLevallois.hpp"
#include "landmarks/paris_bourbonGate.hpp"
#include "landmarks/paris_synagogueNazareth.hpp"
#include "landmarks/paris_hotelGrandOrient.hpp"
#include "landmarks/paris_audit_ministere_culture.hpp"
#include "landmarks/paris_pagodeAsiatiqueRouge.hpp"
#include "landmarks/paris_audit_landscape.hpp"
#include "landmarks/paris_audit_champs_pavilions.hpp"
#include "landmarks/paris_egliseSaintPierre.hpp"
#include "landmarks/paris_audit_iron_halls.hpp"
#include "landmarks/paris_egliseSaintMarcel.hpp"
#include "landmarks/paris_audit_refuge.hpp"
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
#include "landmarks/paris_louvre_pyramid.hpp"
#include "landmarks/paris_louvre_palace.hpp"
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
#include "landmarks/paris_galeries_lafayette.hpp"
#include "landmarks/paris_institut_wings.hpp"
#include "landmarks/paris_grande_arche.hpp"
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
#include "landmarks/sf_conservatory_glasshouse.hpp"
#include "landmarks/sf_legion_of_honor.hpp"
#include "landmarks/sf_alcatraz.hpp"
#include "landmarks/sf_civic_center.hpp"
#include "landmarks/paris_notre_dame_full.hpp"
#include "landmarks/paris_palais_garnier.hpp"
#include "landmarks/paris_arc_de_triomphe.hpp"
#include "landmarks/paris_kit_recipes.hpp"
#include "landmarks/paris_palaces_showfront.hpp"
#include "landmarks/paris_museums_enframe.hpp"
#include "landmarks/paris_moulin_rouge.hpp"
#include "landmarks/paris_opera_bastille.hpp"
#include "landmarks/sf_golden_gate.hpp"
#include "landmarks/sf_bay_bridge.hpp"
#include "landmarks/paris_saint_eustache.hpp"
#include "landmarks/paris_lmt14.hpp"
#include "landmarks/paris_lmt15.hpp"
#include "landmarks/sf_lmt17.hpp"
#include "landmarks/sf_lmf5.hpp"  // lmF5
#include "landmarks/paris_lmf5_wall_fountain.hpp"  // lmF5
#include "landmarks/paris_lmf8.hpp"  // lmF8
#include "landmarks/paris_lmt18.hpp"
#include "landmarks/paris_lmt19.hpp"
#include "landmarks/paris_lmt25.hpp"
#include "landmarks/sf_lmt27.hpp"
#include "landmarks/paris_lmt28.hpp"
#include "landmarks/paris_lmt29.hpp"
#include "landmarks/paris_lmt30.hpp"
#include "landmarks/paris_lmt31.hpp"
#include "landmarks/paris_lmf4.hpp"
#include "landmarks/paris_lmf6.hpp"
#include "landmarks/paris_lmf11.hpp"
#include "js_tan.hpp"

using namespace geo;
static const double EPS = 1e-9;
static const int FAIL_SHOW = std::getenv("LT_FAILSHOW") ? std::atoi(std::getenv("LT_FAILSHOW")) : 12;  // LT_FAILSHOW=n prints more than the first 12
static int shown = 0;

static std::string fmt(double v) { char b[64]; std::snprintf(b, sizeof b, "%.17g", v); return b; }
static double nv(const Json& j) { return j.type == Json::Num ? j.n : (j.type == Json::Bool ? (double)j.b : std::nan("")); }
static bool nul(const Json& j) { return j.isNull() || (j.type == Json::Obj && j.has("__u")); }
static Rgb C(const Json& j) { return {nv(j[0]), nv(j[1]), nv(j[2])}; }
static V3 V(const Json& j) { return {nv(j[0]), nv(j[1]), nv(j[2])}; }
static Ring toRing(const Json& j) { Ring r; for (size_t i = 0; i < j.size(); i++) r.push_back({nv(j[i]["x"]), nv(j[i]["z"])}); return r; }
static Json jRing(const Ring& r) { Json a = Json::array(); for (auto& p : r) { Json o = Json::object(); o.set("x", p.x); o.set("z", p.z); a.push(o); } return a; }
static Json jP(const P2& p) { Json o = Json::object(); o.set("x", p.x); o.set("z", p.z); return o; }
static Json jV(const V3& v) { Json a = Json::array(); for (double d : v) a.push(d); return a; }
static Face faceOf(const std::string& s) { return s == "-z" ? Face::mz : s == "+z" ? Face::pz : s == "-x" ? Face::mx : Face::px; }
static double opt(const Json& a, size_t i, double d) { return i < a.size() && !nul(a[i]) ? nv(a[i]) : d; }

static std::string cmpStream(const char* what, const Json& e, const std::vector<double>& a) {
  if (e.size() != a.size()) return std::string(what) + " count: want " + std::to_string(e.size()) + " got " + std::to_string(a.size());
  for (size_t i = 0; i < a.size(); i++) {
    const double w = nv(e[i]);
    if (!(std::isnan(w) ? !std::isfinite(a[i]) : numEq(w, a[i], EPS))) return std::string(what) + "[" + std::to_string(i) + "]: want " + fmt(w) + " got " + fmt(a[i]);
  }
  return "";
}
static std::string cmpMesh(const Json& m, const MeshBuilder& mb);
// the side channels the golden writes only when non-empty (landmarks.ts mesh()): R rotors (each with its own sub-mesh), GR grounds, DK decks, W water, PL plants
static std::string cmpRing(const char* what, const Json& e, const std::vector<P2>& a) {
  if (e.size() != a.size()) return std::string(what) + " ring count: want " + std::to_string(e.size()) + " got " + std::to_string(a.size());
  for (size_t i = 0; i < a.size(); i++) if (!numEq(nv(e[i]["x"]), a[i].x, EPS) || !numEq(nv(e[i]["z"]), a[i].z, EPS)) return std::string(what) + " ring[" + std::to_string(i) + "]: want " + fmt(nv(e[i]["x"])) + "," + fmt(nv(e[i]["z"])) + " got " + fmt(a[i].x) + "," + fmt(a[i].z);
  return "";
}
static std::string g_curLandmark;  // set by the main loop: cmpSide skips the W channel of a builder whose water needs an unported library
static bool wSkipped() { return false; }
// port/golden/sg-ported.json: the names whose signs the golden keeps (golden/landmarks.ts SG_PORTED)
static bool sgCompared(const std::string& name) {
  static std::set<std::string> names; static bool loaded = false;
  if (std::getenv("SGALL")) return true;
  if (!loaded) { loaded = true; std::ifstream f("port/golden/sg-ported.json"); std::stringstream b; b << f.rdbuf(); const std::string t = b.str();
    for (size_t i = t.find('"'); i != std::string::npos; ) { const size_t e = t.find('"', i + 1); if (e == std::string::npos) break; names.insert(t.substr(i + 1, e - i - 1)); i = t.find('"', e + 1); } }
  return names.count(name) > 0;
}
static std::string cmpSide(const Json& m, const MeshBuilder& mb) {
  std::string d;
  const size_t nR = m.has("R") ? m["R"].size() : 0, nG = m.has("GR") ? m["GR"].size() : 0, nD = m.has("DK") ? m["DK"].size() : 0;
  if (nR != mb.rotors.size()) return "R count: want " + std::to_string(nR) + " got " + std::to_string(mb.rotors.size());
  for (size_t k = 0; k < nR; k++) {
    const Json& r = m["R"][k]; const Rotor& q = mb.rotors[k];
    const double got[7] = {q.x, q.y, q.z, q.nx, q.ny, q.nz, q.rpm}; const char* nm[7] = {"x", "y", "z", "nx", "ny", "nz", "rpm"};
    for (int i = 0; i < 7; i++) if (!numEq(nv(r[nm[i]]), got[i], EPS)) return "R[" + std::to_string(k) + "]." + nm[i] + ": want " + fmt(nv(r[nm[i]])) + " got " + fmt(got[i]);
    if (!(d = cmpMesh(r["mesh"], *q.mb)).empty()) return "R[" + std::to_string(k) + "] mesh " + d;
  }
  if (nG != mb.grounds.size()) return "GR count: want " + std::to_string(nG) + " got " + std::to_string(mb.grounds.size());
  for (size_t k = 0; k < nG; k++) if (!(d = cmpRing("GR", m["GR"][k], mb.grounds[k])).empty()) return "GR[" + std::to_string(k) + "] " + d;
  if (nD != mb.decks.size()) return "DK count: want " + std::to_string(nD) + " got " + std::to_string(mb.decks.size());
  for (size_t k = 0; k < nD; k++) {
    const Json& e = m["DK"][k]; const DeckReq& q = mb.decks[k]; const std::string at = "DK[" + std::to_string(k) + "]";
    if (!(d = cmpRing("DK", e["ring"], q.ring)).empty()) return at + " " + d;
    if (!numEq(nv(e["y"]), q.y, EPS)) return at + ".y: want " + fmt(nv(e["y"])) + " got " + fmt(q.y);
    if (e.has("keepOff") != q.hasKeepOff || (q.hasKeepOff && !numEq(nv(e["keepOff"]), q.keepOff, EPS))) return at + ".keepOff";
    if (e.has("trees") != q.hasTrees || (q.hasTrees && nv(e["trees"]) != (double)q.trees)) return at + ".trees";
    if (e.has("shrubs") != q.hasShrubs || (q.hasShrubs && nv(e["shrubs"]) != (double)q.shrubs)) return at + ".shrubs";
    if (e.has("spacing") != q.hasSpacing || (q.hasSpacing && !numEq(nv(e["spacing"]), q.spacing, EPS))) return at + ".spacing";
    if (e.has("form") != q.hasForm || (q.hasForm && (e["form"]["form"].s != q.form || !numEq(nv(e["form"]["h"][0]), q.formH[0], EPS) || !numEq(nv(e["form"]["h"][1]), q.formH[1], EPS)))) return at + ".form";
  }
  // W water features (raw WaterFeature; an omitted optional compares as its water.ts default), PL library plants
  const size_t nW = m.has("W") ? m["W"].size() : 0, nP = m.has("PL") ? m["PL"].size() : 0;
  if (wSkipped()) {} else if (nW != mb.water.size()) return "W count: want " + std::to_string(nW) + " got " + std::to_string(mb.water.size());
  for (size_t k = 0; k < (wSkipped() ? 0 : nW); k++) {
    using geo::water::Feature;
    const Json& e = m["W"][k]; const Feature& q = mb.water[k]; const std::string at = "W[" + std::to_string(k) + "]";
    const std::string kd = e["kind"].s; const Feature::Kind ek = kd == "jet" ? Feature::Jet : kd == "sheet" ? Feature::Sheet : kd == "pool" ? Feature::Pool : Feature::Splash;
    if (ek != q.kind) return at + ".kind: want " + kd;
    auto v3 = [&](const char* nm, const std::array<double, 3>& g) -> std::string {
      if (!e.has(nm)) return at + "." + nm + " missing";
      for (int i = 0; i < 3; i++) if (!numEq(nv(e[nm][i]), g[i], EPS)) return at + "." + nm + "[" + std::to_string(i) + "]: want " + fmt(nv(e[nm][i])) + " got " + fmt(g[i]);
      return "";
    };
    auto num = [&](const char* nm, double dflt, double g) -> std::string {
      const double w = e.has(nm) ? nv(e[nm]) : dflt;
      return numEq(w, g, EPS) ? "" : at + "." + nm + ": want " + fmt(w) + " got " + fmt(g);
    };
    if (ek == Feature::Jet) {
      if (!(d = v3("at", q.at)).empty() || !(d = v3("v", q.v)).empty() || !(d = num("width", 0.08, q.width)).empty() || !(d = num("spread", 0.25, q.spread)).empty()) return d;
      if (e.has("land") != q.hasLand || (q.hasLand && !numEq(nv(e["land"]), q.land, EPS))) return at + ".land";
    } else if (ek == Feature::Sheet) {
      if (!(d = v3("a", q.a)).empty() || !(d = v3("b", q.b)).empty() || !(d = num("out", 0.6, q.out)).empty() || !(d = num("drop", 0, q.drop)).empty()) return d;
    } else if (ek == Feature::Pool) {
      if (e["ring"].size() != q.ring.size()) return at + " ring count: want " + std::to_string(e["ring"].size()) + " got " + std::to_string(q.ring.size());
      for (size_t i = 0; i < q.ring.size(); i++) if (!numEq(nv(e["ring"][i]["x"]), q.ring[i].x, EPS) || !numEq(nv(e["ring"][i]["z"]), q.ring[i].z, EPS)) return at + ".ring[" + std::to_string(i) + "]";
      if (!(d = num("y", 0, q.y)).empty()) return d;
      const std::array<double, 3> dc{0.18, 0.34, 0.38};
      for (int i = 0; i < 3; i++) if (!numEq(e.has("colour") ? nv(e["colour"][i]) : dc[i], q.colour[i], EPS)) return at + ".colour[" + std::to_string(i) + "]";
    } else {
      if (!(d = v3("at", q.at)).empty() || !(d = num("r", 0, q.r)).empty()) return d;
    }
  }
  if (nP != mb.plants.size()) return "PL count: want " + std::to_string(nP) + " got " + std::to_string(mb.plants.size());
  for (size_t k = 0; k < nP; k++) {
    const Json& e = m["PL"][k]; const PlantReq& q = mb.plants[k]; const std::string at = "PL[" + std::to_string(k) + "]";
    if (e["species"].s != q.species) return at + ".species: want " + e["species"].s + " got " + q.species;
    const char* nm[4] = {"x", "z", "h", "spin"}; const double got[4] = {q.x, q.z, q.h, q.spin};
    for (int i = 0; i < 4; i++) if (!numEq(nv(e[nm[i]]), got[i], EPS)) return at + "." + nm[i] + ": want " + fmt(nv(e[nm[i]])) + " got " + fmt(got[i]);
    if (e.has("dy") != q.hasDy || (q.hasDy && !numEq(nv(e["dy"]), q.dy, EPS))) return at + ".dy";
  }
  // SG signs (signage.ts PlacedSign): spec, then the place; only in the golden for the SG_PORTED names
  // a landmark not in port/golden/sg-ported.json has no SG in the golden whatever its port emits: not compared (SGALL=1 compares all)
  if (!m.has("SG") && !sgCompared(g_curLandmark)) return "";
  const size_t nS = m.has("SG") ? m["SG"].size() : 0;
  if (nS != mb.signs.size()) return "SG count: want " + std::to_string(nS) + " got " + std::to_string(mb.signs.size());
  for (size_t k = 0; k < nS; k++) {
    const Json& e = m["SG"][k]; const PlacedSign& q = mb.signs[k]; const SignSpec& sp = q.spec; const std::string at = "SG[" + std::to_string(k) + "]";
    const Json& es = e["spec"];
    auto str = [&](const char* nm, const std::string& g) -> std::string {
      if (es.has(nm) != !g.empty()) return at + "." + nm + (es.has(nm) ? ": want " + es[nm].s + " got none" : ": want none got " + g);
      return es.has(nm) && es[nm].s != g ? at + "." + nm + ": want " + es[nm].s + " got " + g : "";
    };
    auto num = [&](const char* nm, const std::optional<double>& g) -> std::string {
      if (es.has(nm) != g.has_value()) return at + "." + nm + " presence";
      return g && !numEq(nv(es[nm]), *g, EPS) ? at + "." + nm + ": want " + fmt(nv(es[nm])) + " got " + fmt(*g) : "";
    };
    auto col = [&](const char* nm, const std::optional<V3>& g) -> std::string {
      if (es.has(nm) != g.has_value()) return at + "." + nm + " presence";
      if (g) for (int i = 0; i < 3; i++) if (!numEq(nv(es[nm][i]), (*g)[i], EPS)) return at + "." + nm + "[" + std::to_string(i) + "]";
      return "";
    };
    auto flag = [&](const char* nm, const std::optional<bool>& g) -> std::string {
      if (es.has(nm) != g.has_value()) return at + "." + nm + " presence";
      return g && es[nm].b != *g ? at + "." + nm : "";
    };
    for (const std::string& r : {str("type", sp.type), str("text", sp.text), str("face", sp.face), str("lit", sp.lit), str("weight", sp.weight), str("model", sp.model),
                                  num("standoff", sp.standoff), num("w", sp.w), num("tracking", sp.tracking), col("colour", sp.colour), col("panel", sp.panel), col("halo", sp.halo),
                                  flag("italic", sp.italic), flag("vertical", sp.vertical), flag("twoSided", sp.twoSided)})
      if (!r.empty()) return r;
    if (!numEq(nv(es["h"]), sp.h, EPS)) return at + ".h: want " + fmt(nv(es["h"])) + " got " + fmt(sp.h);
    if (es.has("ring") != sp.hasRing) return at + ".ring presence";
    if (sp.hasRing && es["ring"].has("below") != sp.ringBelow.has_value()) return at + ".ring.below presence";
    if (sp.hasRing && sp.ringBelow && es["ring"]["below"].s != *sp.ringBelow) return at + ".ring.below";
    const char* nm[4] = {"x", "y", "z", "heading"}; const double got[4] = {q.x, q.y, q.z, q.heading};
    for (int i = 0; i < 4; i++) if (!numEq(nv(e[nm[i]]), got[i], EPS)) return at + "." + nm[i] + ": want " + fmt(nv(e[nm[i]])) + " got " + fmt(got[i]);
  }
  return "";
}
static std::string cmpMesh(const Json& m, const MeshBuilder& mb) {
  std::string d;
  if (!(d = cmpStream("P", m["P"], mb.positions)).empty()) return d;
  if (!(d = cmpStream("N", m["N"], mb.normals)).empty()) return d;
  if (!(d = cmpStream("U", m["U"], mb.uvs)).empty()) return d;
  if (!(d = cmpStream("C", m["C"], mb.colors)).empty()) return d;
  if (m["I"].size() != mb.indices.size()) return "I count: want " + std::to_string(m["I"].size()) + " got " + std::to_string(mb.indices.size());
  for (size_t i = 0; i < mb.indices.size(); i++) if (m["I"][i].num(-1) != (double)mb.indices[i]) return "I[" + std::to_string(i) + "]: want " + fmt(m["I"][i].num(-1)) + " got " + std::to_string(mb.indices[i]);
  return cmpSide(m, mb);
}

static MeshBuilder samplePart(int k) {
  MeshBuilder m;
  block(m, -2, 2, -1, 0, 0, 3 + k, {0.7, 0.6, 0.5});
  pane(m, Face::mz, -1, 0.5, 1, 1.2 + k, 1.5, {0.2, 0.2, 0.25});
  prism(m, 1, 1, 0, 2, 0.5, 6 + k, {0.4, 0.5, 0.6}, 0, 0.3);
  if (k) pediment(m, -2, 2, -1.2, 3 + k, 1.2, 0.6, {0.8, 0.8, 0.7});
  return m;
}
static Fit toFit(const Json& j) {
  Fit f; f.hx = nv(j["hx"]); f.hz = nv(j["hz"]); f.height = nv(j["height"]);
  if (j.has("ring") && !nul(j["ring"])) f.ring = toRing(j["ring"]);
  if (j.has("holes") && !nul(j["holes"])) { std::vector<Ring> hs; for (size_t i = 0; i < j["holes"].size(); i++) hs.push_back(toRing(j["holes"][i])); f.holes = hs; }
  if (j.has("grade") && !nul(j["grade"])) f.grade = nv(j["grade"]);
  return f;
}
static ColumnOpts toOpts(const Json& j) {
  ColumnOpts o;
  if (j.type != Json::Obj) return o;
  if (j.has("order")) { const auto& s = j["order"].s; o.order = s == "tuscan" ? ColumnOrder::tuscan : s == "doric" ? ColumnOrder::doric : s == "ionic" ? ColumnOrder::ionic : ColumnOrder::corinthian; }
  if (j.has("tier")) { const auto& s = j["tier"].s; o.tier = s == "near" ? ColumnTier::near : s == "mid" ? ColumnTier::mid : ColumnTier::far; }
  if (j.has("tag")) o.tag = nv(j["tag"]);
  if (j.has("heading")) o.heading = nv(j["heading"]);
  if (j.has("flutes")) o.flutes = j["flutes"].b;
  if (j.has("trim")) o.trim = C(j["trim"]);
  return o;
}

// ---- escalations (agent-sonnet-esc): showfront letters, enframe tools, models boxSubdivided/slopedSlab ----
static palaces::LetterOpts toLO(const Json& j) {
  palaces::LetterOpts o{nv(j["h"]), C(j["c"])};
  if (j.has("wide") && !nul(j["wide"])) o.wide = nv(j["wide"]);
  if (j.has("th") && !nul(j["th"])) o.th = nv(j["th"]);
  if (j.has("gap") && !nul(j["gap"])) o.gap = nv(j["gap"]);
  if (j.has("tag") && !nul(j["tag"])) o.tag = nv(j["tag"]);
  if (j.has("d") && !nul(j["d"])) o.d = nv(j["d"]);
  o.both = j.has("both") && j["both"].b;
  return o;
}
static std::vector<enframe::EN> toEN(const Json& j) { std::vector<enframe::EN> r; for (size_t i = 0; i < j.size(); i++) r.push_back({nv(j[i][0]), nv(j[i][1])}); return r; }
static Json jEN(const enframe::EN& e) { Json a = Json::array(); a.push(e[0]); a.push(e[1]); return a; }
static Json jENs(const std::vector<enframe::EN>& r) { Json a = Json::array(); for (auto& e : r) a.push(jEN(e)); return a; }
// the fit of a frame case: the footprint, the ground, and (with `rot`) a toLocal turning a world point about (cx, cz) as placeSteps does
static Fit frameFit(const Json& f) {
  Fit r = toFit(f);
  if (f.has("rot")) {
    const double rot = nv(f["rot"]), cx = nv(f["cx"]), cz = nv(f["cz"]);
    r.toLocal = [=](double wx, double wz) -> P2 { const double dx = wx - cx, dz = wz - cz; return {dx * jsCos(rot) - dz * jsSin(rot), dx * jsSin(rot) + dz * jsCos(rot)}; };
  }
  if (f.has("gk") && !nul(f["gk"])) { const double g0 = nv(f["gk"][0]), g1 = nv(f["gk"][1]), g2 = nv(f["gk"][2]); r.groundAt = [=](double x, double z) { return g0 + g1 * x + g2 * z; }; }
  if (f.has("baseY") && !nul(f["baseY"])) r.baseY = nv(f["baseY"]);
  return r;
}
// the same drawing program as toolsDemo in golden/landmarks.ts
static void toolsDemo(enframe::Tools T) {
  using enframe::EN;
  const std::vector<EN> sq = {{0, 0}, {6, 0}, {6, 4}, {0, 4}};
  const std::vector<EN> sqCW(sq.rbegin(), sq.rend());
  const std::vector<EN> Lp = {{0, 0}, {8, 0}, {8, 3}, {3, 3}, {3, 7}, {0, 7}};
  const Rgb side = {0.8, 0.7, 0.6}, top = {0.5, 0.5, 0.52};
  T.poly({{0, 0, 0}, {4, 0, 0}, {4, 0, 3}, {0, 0, 3}}, {0.5, 0.4, 0.3}, {0, -1, 0});
  T.poly({{0, 0, 0}, {4, 0, 0}, {5, 0, 2}, {2, 0, 4}, {-1, 0, 2}}, {0.3, 0.4, 0.5}, {0, 1, 0});
  T.poly({{0, 0, 0}, {1, 0, 0}}, {0.3, 0.4, 0.5}, {0, 1, 0});
  T.mottled({{{0, 0, 0}, {7, 0, 0}, {7, 0, 5}, {0, 0, 5}}}, {0.6, 0.6, 0.55}, {0, -1, 0});
  T.mottled({{{0, 0, 0}, {7, 2, 0}, {7, 2, 5}, {0, 0, 5}}}, {0.6, 0.6, 0.55}, {0, -1, 0}, 1.6, 0.06);
  T.cap(Lp, 5, {0.5, 0.5, 0.5});
  T.wall({0, 0}, {6, 0}, 0, 4, {0.7, 0.7, 0.7});
  T.wall({0, 0}, {6, 3}, 1, [](double e, double n) { return 4 + 0.1 * e + 0.05 * n; }, {0.7, 0.6, 0.5}, 2, 0.04);
  T.wall({0, 0}, {0.01, 0}, 0, 4, {0.7, 0.7, 0.7});
  T.prism(sq, 0, 5, side);
  T.prism(sqCW, 1, 6, side, std::nullopt);
  T.prism(Lp, 0, 4, side, top, 3, 0.02);
  T.prism(sq, 0, [](double e, double) { return 5 + 0.2 * e; }, side, top);
  T.prism(sq, [](double e, double) { return 0.1 * e; }, 7, side, top, 2);
  T.beam({0, 0, 0}, {0, 0, 5}, 0.3, {0.4, 0.4, 0.4});
  T.beam({0, 0, 0}, {4, 3, 2}, 0.2, {0.4, 0.4, 0.4}, 0.4);
  T.beam({1, 1, 1}, {1, 1, 1.0005}, 0.2, {0.4, 0.4, 0.4});
  T.band({{0, 0}, {10, 0}}, {{0, 3}, {10, 3}}, 0, 5, side, top);
  T.band({{10, 3}, {0, 3}}, {{10, 0}, {0, 0}}, 1, 4, side, top, 2.5, 0.05);
  T.band({{0, 0}, {5, -1}, {10, 0}}, {{0, 4}, {5, 3}, {10, 4}}, 0, 6, side, top, 3, 0.02);
}

static void runPrim(const std::string& name, const Json& a, MeshBuilder& m) {
  auto n = [&](size_t i) { return nv(a[i]); };
  if (name == "box") box(m, n(0), n(1), n(2), n(3), n(4), n(5), C(a[6]), opt(a, 7, BODY));
  else if (name == "prism") prism(m, n(0), n(1), n(2), n(3), n(4), (int)n(5), C(a[6]), opt(a, 7, FIXED), opt(a, 8, -1), nul(a[9]) ? true : a[9].b, opt(a, 10, 0));
  else if (name == "disc") disc(m, n(0), n(1), n(2), n(3), C(a[4]), opt(a, 5, FIXED), (int)opt(a, 6, 10));
  else if (name == "block") block(m, n(0), n(1), n(2), n(3), n(4), n(5), C(a[6]));
  else if (name == "roof") roof(m, n(0), n(1), n(2), n(3), n(4), n(5), n(6), n(7), C(a[8]));
  else if (name == "pane") pane(m, faceOf(a[0].s), n(1), n(2), n(3), n(4), n(5), C(a[6]), opt(a, 7, 0.05));
  else if (name == "windows") { Rgb fr; const bool has = a.size() > 9 && !nul(a[9]); if (has) fr = C(a[9]); windows(m, faceOf(a[0].s), n(1), n(2), n(3), n(4), n(5), n(6), n(7), C(a[8]), has ? &fr : nullptr); }
  else if (name == "archedPane") archedPane(m, n(0), n(1), n(2), n(3), n(4), C(a[5]));
  else if (name == "pointedPane") pointedPane(m, n(0), n(1), n(2), n(3), n(4), C(a[5]));
  else if (name == "pediment") pediment(m, n(0), n(1), n(2), n(3), n(4), n(5), C(a[6]));
  else if (name == "dome") { Rgb rb; const bool has = a.size() > 7 && !nul(a[7]); if (has) rb = C(a[7]); dome(m, n(0), n(1), n(2), n(3), n(4), C(a[5]), (int)opt(a, 6, 16), has ? &rb : nullptr); }
  else if (name == "pinnacle") pinnacle(m, n(0), n(1), n(2), n(3), n(4), C(a[5]));
  else if (name == "turret") turret(m, n(0), n(1), n(2), n(3), n(4), n(5), C(a[6]), C(a[7]));
  else if (name == "column" || name == "classicalColumn") {
    const ColumnOpts o = a.size() > 6 ? toOpts(a[6]) : ColumnOpts{};
    if (name == "column") column(m, n(0), n(1), n(2), n(3), n(4), C(a[5]), o); else classicalColumn(m, n(0), n(1), n(2), n(3), n(4), C(a[5]), o);
  } else if (name == "lathe") {
    LatheProfile p; for (size_t i = 0; i < a[2].size(); i++) p.push_back({nv(a[2][i][0]), nv(a[2][i][1])});
    column_ts::lathe(m, n(0), n(1), p, (int)n(3), C(a[4]), opt(a, 5, FIXED), opt(a, 6, 0));
  } else if (name == "beam") beam(m, V(a[0]), V(a[1]), n(2), C(a[3]), a.size() > 4 && !nul(a[4]) ? n(4) : NAN);
  else if (name == "boxAlong") boxAlong(m, n(0), n(1), n(2), n(3), n(4), n(5), n(6), C(a[7]), opt(a, 8, 0));
  else if (name == "courtFacade") {
    const Json& o = a[2];
    CourtFacadeOpts c; c.stone = C(o["stone"]); c.trim = C(o["trim"]); c.dark = C(o["dark"]);
    c.reliefs = o.has("reliefs") && o["reliefs"].b; c.lucarnes = o.has("lucarnes") && o["lucarnes"].b; c.passage = o.has("passage") && o["passage"].b;
    if (o.has("ground")) c.ground = nv(o["ground"]);
    courtFacade(m, n(0), n(1), c);
  } else if (name == "rotated") rotated(m, samplePart((int)n(0)), n(1));
  else if (name == "fourSides") fourSides(m, samplePart((int)n(0)));
  else if (name == "placed") placed(m, samplePart((int)n(0)), n(1), n(2), n(3));
  else if (name == "courtWalls") {
    courtWalls(m, toFit(a[0]), [](MeshBuilder& q, double len, CourtWall which) {
      CourtFacadeOpts c; c.stone = {0.8, 0.75, 0.65}; c.trim = {0.9, 0.88, 0.8}; c.dark = {0.1, 0.1, 0.12};
      c.reliefs = which == CourtWall::far; c.lucarnes = which != CourtWall::side; c.passage = which == CourtWall::near;
      courtFacade(q, len, 10 + (which == CourtWall::far ? 2 : which == CourtWall::near ? 0 : 1), c);
    });
  }
  else if (name == "roseWindow") {
    const Json& o = a[5]; gothic::Rose r; r.stone = C(o["stone"]); r.glass = C(o["glass"]);
    if (o.has("spokes")) r.spokes = (int)nv(o["spokes"]);
    if (o.has("d")) r.d = nv(o["d"]);
    if (o.has("panel")) r.panel = nv(o["panel"]);
    if (o.has("far")) r.far = o["far"].b;
    gothic::roseWindow(gothic::faceFrame(m, faceOf(a[0].s), n(1)), n(2), n(3), n(4), r);
  } else if (name == "gothicBalustrade") {
    const Json& o = a[6]; gothic::BalustradeOpts b; b.stone = C(o["stone"]);
    if (o.has("d")) b.d = nv(o["d"]);
    if (o.has("pitch")) b.pitch = nv(o["pitch"]);
    if (o.has("every")) b.every = nv(o["every"]);
    gothic::gothicBalustrade(gothic::faceFrame(m, faceOf(a[0].s), n(1)), n(2), n(3), n(4), n(5), b);
  } else if (name == "gothicPinnacle") gothic::pinnacle(m, n(0), n(1), n(2), n(3), n(4), C(a[5]), (int)n(6));
  else if (name == "flyingButtress") {
    const Json& o = a[4]; gothic::FlyerOpts fo;
    if (o.has("k")) fo.k = (int)nv(o["k"]);
    if (o.has("drop")) fo.drop = nv(o["drop"]);
    if (o.has("thin")) fo.thin = nv(o["thin"]);
    gothic::flyingButtress(m, V(a[0]), V(a[1]), n(2), C(a[3]), fo);
  } else if (name == "gothicPortal") {
    const Json& o = a[6]; gothic::PortalOpts po; po.stone = C(o["stone"]); po.dark = C(o["dark"]); po.door = C(o["door"]);
    if (o.has("depth")) po.depth = nv(o["depth"]);
    if (o.has("orders")) po.orders = (int)nv(o["orders"]);
    if (o.has("head")) po.head = o["head"].s == "pointed" ? gothic::Head::pointed : gothic::Head::round;
    gothic::gothicPortal(gothic::faceFrame(m, faceOf(a[0].s), n(1)), n(2), n(3), n(4), n(5), po);
  } else if (name == "cappedTurret") monuments::cappedTurret(m, n(0), n(1), n(2), n(3), n(4), C(a[5]), C(a[6]), a.size() > 7 ? (int)n(7) : 8);
  else if (name == "boxSubdivided") boxSubdivided(m, n(0), n(1), n(2), n(3), n(4), n(5), C(a[6]), opt(a, 7, BODY), opt(a, 8, 20));
  else if (name == "slopedSlab") {
    const double p0 = n(4), p1 = n(5), p2 = n(6);
    slopedSlab(m, n(0), n(1), n(2), n(3), [=](double z) { return p0 + p1 * z + p2 * z * z; }, n(7), C(a[8]), opt(a, 9, BODY), opt(a, 10, 20), opt(a, 11, 20));
  }
  else if (name == "lettersOn") palaces::lettersOn(m, faceOf(a[0].s), n(1), n(2), n(3), a[4].s, toLO(a[5]));
  else if (name == "lettersRound") palaces::lettersRound(m, n(0), n(1), n(2), n(3), n(4), n(5), a[6].s, toLO(a[7]));
  else if (name == "lettersAlong") palaces::lettersAlong(m, {nv(a[0]["x"]), nv(a[0]["z"])}, {nv(a[1]["x"]), nv(a[1]["z"])}, n(2), n(3), a[4].s, toLO(a[5]));
  else if (name == "bandRound") {
    palaces::BandOpts o;
    if (a.size() > 9 && !nul(a[9])) {
      const Json& j = a[9];
      if (j.has("segs")) o.segs = nv(j["segs"]);
      if (j.has("tag")) o.tag = nv(j["tag"]);
      if (j.has("flare")) o.flare = nv(j["flare"]);
    }
    palaces::bandRound(m, n(0), n(1), n(2), n(3), n(4), n(5), n(6), n(7), C(a[8]), o);
  }
  else if (name == "capRound") palaces::capRound(m, n(0), n(1), n(2), n(3), n(4), n(5), n(6), C(a[7]), a.size() > 8 && !nul(a[8]) ? a[8].b : true, opt(a, 9, 10));
  else if (name == "litOn") palaces::litOn(m, faceOf(a[0].s), n(1), n(2), n(3), n(4), n(5), C(a[6]), opt(a, 7, 0.08));
  else if (name == "discFront") palaces::discFront(m, n(0), n(1), n(2), n(3), C(a[4]), opt(a, 5, FIXED), opt(a, 6, 14));
  else if (name == "enframeTools") {
    const Fit f = frameFit(a[1]);
    const bool isEN = a.size() > 2 && !nul(a[2]);
    toolsDemo(enframe::tools(m, isEN ? enframe::registerRingEN(toEN(a[0]), f) : enframe::registerRing(toEN(a[0]), f)));
  }
  else { std::printf("unknown prim %s\n", name.c_str()); std::exit(2); }
}

static Json jFit(const FitResult& f) {
  Json o = Json::object();
  o.set("hx", f.fit.hx); o.set("hz", f.fit.hz); o.set("height", f.fit.height); o.set("cx", f.cx); o.set("cz", f.cz); o.set("rotation", f.rotation);
  return o;
}
static Json jBox(const FitBox& f) { Json o = Json::object(); o.set("cx", f.cx); o.set("cz", f.cz); o.set("rotation", f.rotation); o.set("hx", f.hx); o.set("hz", f.hz); return o; }
static std::vector<PartLike> toParts(const Json& j) {
  std::vector<PartLike> ps;
  for (size_t i = 0; i < j.size(); i++) {
    PartLike p;
    for (size_t k = 0; k < j[i]["ring"].size(); k++) p.ring.push_back(nv(j[i]["ring"][k]));
    if (j[i].has("height")) p.height = nv(j[i]["height"]);
    if (j[i].has("minHeight")) p.minHeight = nv(j[i]["minHeight"]);
    ps.push_back(p);
  }
  return ps;
}

static Json runData(const std::string& name, const Json& a) {
  if (name == "edgeAt") {
    const EdgeAt e = edgeAt(toRing(a["ring"]), (int)nv(a["i"]));
    Json o = Json::object();
    o.set("a", jP(e.a)); o.set("b", jP(e.b)); o.set("tx", e.tx); o.set("tz", e.tz); o.set("nx", e.nx); o.set("nz", e.nz); o.set("L", e.L); o.set("heading", e.heading); o.set("mid", jP(e.mid));
    return o;
  }
  if (name == "longestEdge") return Json(longestEdge(toRing(a["ring"])));
  if (name == "roundRing") return jRing(roundRing(toRing(a["ring"]), nv(a["r"]), (int)nv(a["n"])));
  if (name == "offsetRing") return jRing(offsetRing(toRing(a["ring"]), nv(a["d"])));
  if (name == "setbackTiers") {
    std::vector<SetbackTier> tiers;
    for (size_t i = 0; i < a["tiers"].size(); i++) tiers.push_back({nv(a["tiers"][i]["height"]), a["tiers"][i].has("inset") ? nv(a["tiers"][i]["inset"]) : 0});
    Json calls = Json::array();
    const SetbackResult r = setbackTiers(toRing(a["ring"]), nv(a["y0"]), tiers, [&](const Ring& rg, double y0, double y1, int i) {
      Json c = Json::object(); c.set("ring", jRing(rg)); c.set("y0", y0); c.set("y1", y1); c.set("i", i); calls.push(c);
    });
    Json o = Json::object(); o.set("ring", jRing(r.ring)); o.set("y", r.y); o.set("calls", calls);
    return o;
  }
  if (name == "fitTo") return jFit(fitTo(toRing(a["ring"]), nv(a["height"])));
  if (name == "fitMinArea") return jFit(fitMinArea(toRing(a["ring"]), nv(a["height"])));
  if (name == "fitAlong") return jFit(fitAlong(toRing(a["ring"]), nv(a["dir"]), nv(a["height"])));
  if (name == "fitFront") return jBox(fitFront(toRing(a["ring"]), nv(a["bearing"])));
  if (name == "fitSnug") return jBox(fitSnug(toRing(a["ring"]), nv(a["bearing"])));
  if (name == "fitAt") return jBox(fitAt(toRing(a["ring"]), nv(a["bearing"])));
  if (name == "convexHull") return jRing(landmarks_ts::convexHull(toRing(a["pts"])));
  if (name == "rectRing") return jRing(rectRing(nv(a["cx"]), nv(a["cz"]), nv(a["hx"]), nv(a["hz"]), nv(a["rotation"])));
  if (name == "inFrame") return jRing(inFrame(toRing(a["ring"]), nv(a["cx"]), nv(a["cz"]), nv(a["rotation"])));
  if (name == "pointInRing") return Json(pointInRing(nv(a["x"]), nv(a["z"]), toRing(a["ring"])));
  if (name == "distanceToRing") return Json(distanceToRing(nv(a["x"]), nv(a["z"]), toRing(a["ring"])));
  if (name == "shrink") return jRing(shrinkRing(toRing(a["ring"])));
  if (name == "inward") return jRing(inwardRing(toRing(a["ring"]), nv(a["d"])));
  if (name == "partsUnion") {
    const auto u = partsUnion(toParts(a["parts"]));
    if (!u) return Json();
    Json o = Json::object(); o.set("hull", jRing(u->hull)); o.set("height", u->height);
    return o;
  }
  if (name == "groundedParts") {
    Json r = Json::array();
    for (const PartLike& p : groundedParts(toParts(a["parts"]))) r.push(Json("1:" + std::to_string(p.ring.size())));
    return r;
  }
  if (name == "stream") {
    Json r = Json::array();
    for (size_t i = 0; i < a.size(); i++) { Stream st = stream(nv(a[i])); Json row = Json::array(); for (int k = 0; k < 8; k++) row.push(Json(st())); r.push(row); }
    return r;
  }
  if (name == "pickStyle") {
    Json r = Json::array();
    for (const char* wall : {"stone", "brickStone", "brick", "render", "concrete", "glass"})
      for (const char* windows : {"dressed", "segmental", "wide", "horizontal", "balanced", "arched", "continuous", "vertical"})
        for (int sd = 1; sd <= 12; sd++) {
          CivicSpec cs; cs.wall = wall; cs.windows = windows; cs.roof = sd % 3 ? "slate" : "mansard"; cs.centre = sd % 4 ? "pediment" : "door"; cs.seed = sd;
          const civic_ts::Style st = pickStyle(cs);
          Json o = Json::object();
          o.set("ground", st.ground); o.set("cornice", st.cornice); o.set("quoins", st.quoins); o.set("attic", st.attic); o.set("edge", st.edge);
          o.set("windows", st.windows ? Json(*st.windows) : Json()); o.set("hue", st.hue); o.set("canopy", st.canopy);
          o.set("sides", st.sides ? Json(*st.sides) : Json()); o.set("accent", st.accent); o.set("clock", st.clock);
          r.push(o);
        }
    return r;
  }
  if (name == "hex") { Json r = Json::array(); for (size_t i = 0; i < a.size(); i++) r.push(jV(hex(a[i].s))); return r; }
  if (name == "shade") return jV(shade(C(a[0]), nv(a[1])));
  if (name == "tierFor") { Json r = Json::array(); for (size_t i = 0; i < a.size(); i++) { const ColumnTier t = tierFor(nv(a[i])); r.push(Json(t == ColumnTier::near ? "near" : t == ColumnTier::mid ? "mid" : "far")); } return r; }
  if (name == "surfaceTag") { Json r = Json::array(); for (size_t i = 0; i < a.size(); i++) r.push(Json(surfaceTag(a[i].s))); return r; }
  if (name == "frame") {
    const Fit f = frameFit(a["fit"]);
    const enframe::Frame F = a["en"].num(0) != 0 ? enframe::registerRingEN(toEN(a["ring"]), f) : enframe::registerRing(toEN(a["ring"]), f);
    Json o = Json::object(), p = Json::array(), nn = Json::array(), xz = Json::array();
    o.set("y0", F.y0);
    for (const auto& q : std::vector<V3>{{0, 0, 0}, {3, -2, 5}, {-6, 4, 1.5}}) p.push(jV(F.p(q[0], q[1], q[2])));
    for (const auto& v : std::vector<V3>{{1, 0, 0}, {0, 1, 0}, {0.3, -0.4, 0.5}}) nn.push(jV(F.n(v)));
    for (const auto& q : std::vector<enframe::EN>{{0, 0}, {7, -3}}) xz.push(jP(F.xz(q[0], q[1])));
    o.set("p", p); o.set("n", nn); o.set("xz", xz);
    return o;
  }
  if (name == "hull") return jENs(enframe::hull(toEN(a["pts"])));
  if (name == "ccwEN") return jENs(enframe::ccwEN(toEN(a["r"])));
  if (name == "arc") return jENs(enframe::arc({nv(a["c"][0]), nv(a["c"][1])}, nv(a["r"]), nv(a["b0"]), nv(a["b1"]), nv(a["n"])));
  if (name == "offsetPath") return jENs(enframe::offsetPath(toEN(a["path"]), nv(a["d"])));
  if (name == "hash") { Json r = Json::array(); for (size_t i = 0; i < a["xs"].size(); i++) r.push(Json(enframe::hash(nv(a["xs"][i][0]), nv(a["xs"][i][1])))); return r; }
  if (name == "mixTone") { Json o = Json::object(); o.set("mix", jV(enframe::mix(C(a["a"]), C(a["b"]), nv(a["t"])))); o.set("tone", jV(enframe::tone(C(a["a"]), 1.7))); return o; }
  if (name == "lettersWidth") {
    Json r = Json::array();
    for (size_t i = 0; i < a["texts"].size(); i++) {
      Json row = Json::array();
      palaces::LetterOpts o1{1.55, {0, 0, 0}}; o1.wide = 0.27; o1.gap = 0.14;
      palaces::LetterOpts o2{1, {0, 0, 0}};
      row.push(Json(palaces::lettersWidth(a["texts"][i].s, o1))); row.push(Json(palaces::lettersWidth(a["texts"][i].s, o2)));
      r.push(row);
    }
    return r;
  }
  if (name == "onRound") { Json r = Json::array(); for (size_t i = 0; i < a["a"].size(); i++) { const auto e = palaces::onRound(1, 2, 4.45, 2.6, nv(a["a"][i])); r.push(jEN({e[0], e[1]})); } return r; }
  if (name == "pal") {
    const palaces::Pal p = a.has("slate") ? monuments::pal(a["stone"].s, a["slate"].s) : monuments::pal(a["stone"].s);
    Json r = Json::array();
    for (const Rgb* c : {&p.stone, &p.trim, &p.deep, &p.glass, &p.slate, &p.lead, &p.gold, &p.dark, &p.bronze}) r.push(jV(*c));
    return r;
  }
  if (name == "jsTan") { Json r = Json::array(); for (size_t i = 0; i < a["xs"].size(); i++) r.push(Json(jsTan(nv(a["xs"][i])))); return r; }
  if (name == "goldenGateDeckY") { Json r = Json::array(); for (size_t i = 0; i < a["zs"].size(); i++) r.push(Json(sf_bridges::goldenGateDeckY(nv(a["zs"][i])))); return r; }
  std::printf("unknown data %s\n", name.c_str()); std::exit(2);
}

static void build(const std::string& name, MeshBuilder& m, const Json& fit) {
  const bool has = !nul(fit);
  const Fit f = has ? frameFit(fit) : Fit{};  // frameFit = toFit, plus the toLocal of a frame fit (rot, cx, cz)
  if (name == "coitTower") coitTower(m, has ? &f : nullptr);
  else if (name == "goldenHydrant") goldenHydrant(m, f);
  else if (name == "colonneVendome") colonneVendome(m);
  else if (name == "tourSaintJacques") tourSaintJacques(m);
  else if (name == "orguesBloc") batch3_towers::orguesBloc(m, f);
  else if (name == "tourTotem") batch3_towers::tourTotem(m, f);
  else if (name == "superItalie") batch3_towers::superItalie(m, f);
  else if (name == "fdsRibbed") batch3_towers::fdsRibbed(m, f);
  else if (name == "fdsBanded") batch3_towers::fdsBanded(m, f);
  else if (name == "fdsBalcon") batch3_towers::fdsBalcon(m, f);
  else if (name == "fdsBronze") batch3_towers::fdsBronze(m, f);
  else if (name == "fdsCristal") batch3_towers::fdsCristal(m, f);
  else if (name == "olympiadesBar") batch3_towers::olympiadesBar(m, f);
  else if (name == "tripode") batch3_towers::tripode(m, f);
  else if (name == "maineMontparnasse") batch3_towers::maineMontparnasse(m, f);
  else if (name == "fdsChimney") batch3_towers::fdsChimney(m, f);
  else if (name == "fdsHachette") batch3_towers::fdsHachette(m, f);
  else if (name == "fdsParisien") batch3_towers::fdsParisien(m, f);
  else if (name == "brutBand") geo::batch8_highrises::brutBand(m, f);
  else if (name == "brutGrey") geo::batch8_highrises::brutGrey(m, f);
  else if (name == "brutWarm") geo::batch8_highrises::brutWarm(m, f);
  else if (name == "brutWhite") geo::batch8_highrises::brutWhite(m, f);
  else if (name == "highriseBands") geo::batch8_highrises::highriseBands(m, f);
  else if (name == "highriseCream") geo::batch8_highrises::highriseCream(m, f);
  else if (name == "highriseGrey") geo::batch8_highrises::highriseGrey(m, f);
  else if (name == "highriseGrid") geo::batch8_highrises::highriseGrid(m, f);
  else if (name == "highriseSand") geo::batch8_highrises::highriseSand(m, f);
  else if (name == "highriseWhite") geo::batch8_highrises::highriseWhite(m, f);
  else if (name == "massenaBeige") geo::batch8_highrises::massenaBeige(m, f);
  else if (name == "massenaWhite") geo::batch8_highrises::massenaWhite(m, f);
  else if (name == "flamelHouse") flamelHouse(m, f);
  else if (name == "louvrePyramid") louvrePyramid(m);
  else if (name == "louvrePalace") louvre::louvrePalace(m);
  else if (name == "palaisChaillot") palais_chaillot::palaisChaillot(m);
  else if (name == "colonneDeJuillet") colonneDeJuillet(m);
  else if (name == "institutDome") institutDome(m);
  else if (name == "salesforceTower") salesforceTower(m, f);
  else if (name == "transamericaPyramid") transamericaPyramid(m, f);
  else if (name == "pompidou") pompidou(m, f);
  else if (name == "hotelDeVille") hotelDeVille(m, f);
  else if (name == "madeleine") madeleine(m, f);
  else if (name == "ferryBuilding") ferryBuilding(m, f);
  else if (name == "eiffelTowerFull") eiffelTowerFull(m);
  else if (name == "montparnasse") far_montparnasse::montparnasse(m);
  else if (name == "notreDame") far_notre_dame::notreDame(m);
  else if (name == "pantheon") far_pantheon::pantheon(m);
  else if (name == "sacreCoeur") far_sacre_coeur::sacreCoeur(m);
  else if (name == "sutroTowerNear") sutroTowerNear(m, has ? &f : nullptr);
  else if (name == "sutroTower") sutroTower(m, has ? &f : nullptr);
  else if (name == "sainteChapelle") sainteChapelle(m, f);
  else if (name == "institutWings") institutWings(m, f);
  else if (name == "grandeArche") grandeArche(m, f);
  else if (name == "areva") areva(m, f);
  else if (name == "decouverte") decouverte(m, f);
  else if (name == "halleFreyssinet") halleFreyssinet(m, f);
  else if (name == "theatreChampsElysees") theatreChampsElysees(m, f);
  else if (name == "hotelSale") hotelSale(m, f);
  else if (name == "porteDoree") porteDoree(m, f);
  else if (name == "hotelToulouse") hotelToulouse(m, f);
  else if (name == "bonMarche") bonMarche(m, f);
  else if (name == "lutetia") lutetia(m, f);
  else if (name == "medicisFountain") medicisFountain(m, f);
  else if (name == "palaisFemme") palaisFemme(m, f);
  else if (name == "bataclan") bataclan(m, f);
  else if (name == "cafeDeFlore") cafeDeFlore(m, f);
  else if (name == "lesDeuxMagots") lesDeuxMagots(m, f);
  else if (name == "fouquets") fouquets(m, f);
  else if (name == "laCoupole") laCoupole(m, f);
  else if (name == "leDome") leDome(m, f);
  else if (name == "laRotonde") laRotonde(m, f);
  else if (name == "maxims") maxims(m, f);
  else if (name == "bouillonChartier") bouillonChartier(m, f);
  else if (name == "laduree") laduree(m, f);
  else if (name == "bercyMinistry") bercyMinistry(m, f);
  else if (name == "grandRex") grandRex(m, f);
  else if (name == "galliera") galliera(m, f);
  else if (name == "gallieraSquare") gallieraSquare(m, f);
  else if (name == "palaisAlma") palaisAlma(m, f);
  else if (name == "russianCentreBlock") russianCentreBlock(m, f);
  else if (name == "canopee") canopee(m, f);
  else if (name == "cathedraleSaintEtienne") cathedraleSaintEtienne(m, f);
  else if (name == "synagogueBuffault") synagogueBuffault(m, f);
  else if (name == "synagogueSainteIsaure") synagogueSainteIsaure(m, f);
  else if (name == "synagogueMichkenot") synagogueMichkenot(m, f);
  else if (name == "synagogueBelleville") synagogueBelleville(m, f);
  else if (name == "synagogueNeuilly") synagogueNeuilly(m, f);
  else if (name == "eglisesSaintsArchanges") eglisesSaintsArchanges(m, f);
  else if (name == "synagogueChasseloup") synagogueChasseloup(m, f);
  else if (name == "cathedraleArmenienne") cathedraleArmenienne(m, f);
  else if (name == "templeAntoiniste") templeAntoiniste(m, f);
  else if (name == "templeAntoiniste17") templeAntoiniste17(m, f);
  else if (name == "templeAntoiniste19") templeAntoiniste19(m, f);
  else if (name == "egliseSaintSerge") egliseSaintSerge(m, f);
  else if (name == "synagogueMjlf") synagogueMjlf(m, f);
  else if (name == "synagogueLesPortesDeLaPaix") synagogueLesPortesDeLaPaix(m, f);
  else if (name == "synagogueRashi") synagogueRashi(m, f);
  else if (name == "synagogueMichkenotYaacov") synagogueMichkenotYaacov(m, f);
  else if (name == "egliseArmenienneIssy") egliseArmenienneIssy(m, f);
  else if (name == "egliseSaintNicolasBoulogne") egliseSaintNicolasBoulogne(m, f);
  else if (name == "egliseSaintSeraphinSarov") egliseSaintSeraphinSarov(m, f);
  else if (name == "chapelleHumanite") chapelleHumanite(m, f);
  else if (name == "synagogueCopernic") synagogueCopernic(m, f);
  else if (name == "theatreTourEiffel") theatreTourEiffel(m, f);
  else if (name == "cremationPereLachaise") cremationPereLachaise(m, f);
  else if (name == "eglisesSaintSava") eglisesSaintSava(m, f);
  else if (villette_has(name)) villette_build(name, m, f);  // villette.ts (lmW20)
  else if (name == "templeAmitie") templeAmitie(m, f);
  else if (name == "immeubleTheosophique") immeubleTheosophique(m, f);
  else if (name == "palaisRoyal") palaisRoyal(m, f);
  else if (name == "bourbonCourts") bourbonCourts(m, f);
  else if (name == "maisonRadio") maisonRadio(m, f);
  else if (name == "luxembourgMuseum") luxembourgMuseum(m, f);
  else if (name == "luxembourgOrangerie") luxembourgOrangerie(m, f);
  else if (name == "louxor") louxor(m, f);
  else if (name == "foliesBergere") foliesBergere(m, f);
  else if (name == "bhv") bhv(m, f);
  else if (name == "hotelFauchon") hotelFauchon(m, f);
  else if (name == "felixPotin") felixPotin(m, f);
  else if (name == "stHonore368") stHonore368(m, f);
  else if (name == "stHonore352") stHonore352(m, f);
  else if (name == "palaisBerlitz") palaisBerlitz(m, f);
  else if (name == "hennebique") hennebique(m, f);
  else if (name == "cercleNationalArmees") cercleNationalArmees(m, f);
  else if (name == "liszt3") liszt3(m, f);
  else if (name == "creditLyonnais") creditLyonnais(m, f);
  else if (name == "liszt7") liszt7(m, f);
  else if (name == "paquebot") paquebot(m, f);
  else if (name == "homeHamonicMasson") homeHamonicMasson(m, f);
  else if (name == "plazaAthenee") plazaAthenee(m, f);
  else if (name == "lesueurOperaBlock") lesueurOperaBlock(m, f);
  else if (name == "carreauTemple") carreauTemple(m, f);
  else if (name == "courComptes") courComptes(m, f);
  else if (name == "malesherbes5") malesherbes5(m, f);
  else if (name == "lePigalle") lePigalle(m, f);
  else if (name == "posteLouvre") posteLouvre(m, f);
  else if (name == "elysee") elysee(m, f);
  else if (name == "stMicroMontrouge") stMicroMontrouge(m, f);
  else if (name == "lumiereBercy") lumiereBercy(m, f);
  else if (name == "passyKennedy") passyKennedy(m, f);
  else if (name == "tribunalCommerce") tribunalCommerce(m, f);
  else if (name == "franceTelevisions") franceTelevisions(m, f);
  else if (name == "tourDGA") tourDGA(m, f);
  else if (name == "tourLaSabliere") tourLaSabliere(m, f);
  else if (name == "grandsMoulins") grandsMoulins(m, f);
  else if (name == "orangeBridge") orangeBridge(m, f);
  else if (name == "bourseTravail") bourseTravail(m, f);
  else if (name == "rochechouart") rochechouart(m, f);
  else if (name == "hyattEtoile") hyattEtoile(m, f);
  else if (name == "creditMutuelBerthier") creditMutuelBerthier(m, f);
  else if (name == "weworkFrance") weworkFrance(m, f);
  else if (name == "keiko") keiko(m, f);
  else if (name == "nuagesTower") nuagesTower(m, f);
  else if (name == "operaComique") operaComique(m, f);
  else if (name == "cigale") cigale(m, f);
  else if (name == "olympia") olympia(m, f);
  else if (name == "chateletTheatre") chateletTheatre(m, f);
  else if (name == "theatreDeLaVille") theatreDeLaVille(m, f);
  else if (name == "hotelMonnaie") hotelMonnaie(m, f);
  else if (name == "tourEria") tourEria(m, f);
  else if (name == "laPacific") laPacific(m, f);
  else if (name == "observatoire") observatoire(m, f);
  else if (name == "egalite") egalite(m, f);
  else if (name == "tourFranklin") tourFranklin(m, f);
  else if (name == "tourEmblem") tourEmblem(m, f);
  else if (name == "observatoireFountain") observatoireFountain(m, f);
  else if (name == "lapinAgile") lapinAgile(m, f);
  else if (name == "tourBasalte") tourBasalte(m, f);
  else if (name == "societeGenerale") societeGenerale(m, f);
  else if (name == "lesGemeaux") lesGemeaux(m, f);
  else if (name == "legionHonneur") legionHonneur(m, f);
  else if (name == "campusea") campusea(m, f);
  else if (name == "tourVoltaire") tourVoltaire(m, f);
  else if (name == "tourSequoia") tourSequoia(m, f);
  else if (name == "brongniart") brongniart(m, f);
  else if (name == "espace21") espace21(m, f);
  else if (name == "quartierAudranB") quartierAudranB(m, f);
  else if (name == "quartierAudranA") quartierAudranA(m, f);
  else if (name == "drouot") drouot(m, f);
  else if (name == "leColisee") leColisee(m, f);
  else if (name == "apollonia") apollonia(m, f);
  else if (name == "residenceLouisPouey") residenceLouisPouey(m, f);
  else if (name == "tokyoParvis") tokyoParvis(m, f);
  else if (name == "odeon") odeon(m, f);
  else if (name == "marcheSaintGermain") marcheSaintGermain(m, f);
  else if (name == "iena") iena(m, f);
  else if (name == "hotelBeauvau") hotelBeauvau(m, f);
  else if (name == "lePacifique") lePacifique(m, f);
  else if (name == "tourIdemia") tourIdemia(m, f);
  else if (name == "tourPascalB") tourPascalB(m, f);
  else if (name == "tourPascalA") tourPascalA(m, f);
  else if (name == "hotelRenaissance") hotelRenaissance(m, f);
  else if (name == "residenceVision80") residenceVision80(m, f);
  else if (name == "tourEnedis") tourEnedis(m, f);
  else if (name == "residenceMarechalLeclerc") residenceMarechalLeclerc(m, f);
  else if (name == "residenceLesDauphins") residenceLesDauphins(m, f);
  else if (name == "kupkaC") kupkaC(m, f);
  else if (name == "kupkaAB") kupkaAB(m, f);
  else if (name == "defensePlaza") defensePlaza(m, f);
  else if (name == "tinoSculptures") batch5_parks::tinoSculptures(m, f);
  else if (name == "tinoStar") batch5_parks::tinoStar(m, f);
  else if (name == "tinoBay") batch5_parks::tinoBay(m, f);
  else if (name == "arsenalBoatsNorth") batch5_parks::arsenalBoatsNorth(m, f);
  else if (name == "arsenalBoatsSouth") batch5_parks::arsenalBoatsSouth(m, f);
  else if (name == "ajaccioStele") batch5_parks::ajaccioStele(m, f);
  else if (name == "ajaccioGroup") batch5_parks::ajaccioGroup(m, f);
  else if (name == "ajaccioBust") batch5_parks::ajaccioBust(m, f);
  else if (name == "boucicautKiosk") batch5_parks::boucicautKiosk(m, f);
  else if (name == "boucicautMonument") batch5_parks::boucicautMonument(m, f);
  else if (name == "fontaineVierge") batch5_parks::fontaineVierge(m, f);
  else if (name == "vivianiStones") batch5_parks::vivianiStones(m, f);
  else if (name == "robinierCrutch") batch5_parks::robinierCrutch(m, f);
  else if (name == "vivianiFontaine") batch5_parks::vivianiFontaine(m, f);
  else if (name == "anneFrankPergola") batch5_parks::anneFrankPergola(m, f);
  else if (name == "cainLapidaire") batch5_parks::cainLapidaire(m, f);
  else if (name == "versaillesPetitTrianon") versaillesPetitTrianon(m, f);
  else if (name == "hameauMaisonReine") hameauMaisonReine(m, f);
  else if (name == "hameauBillard") hameauBillard(m, f);
  else if (name == "hameauMoulin") hameauMoulin(m, f);
  else if (name == "hameauRechauffoir") hameauRechauffoir(m, f);
  else if (name == "hameauBoudoir") hameauBoudoir(m, f);
  else if (name == "hameauLaiterie") hameauLaiterie(m, f);
  else if (name == "hameauColombier") hameauColombier(m, f);
  else if (name == "hameauGarde") hameauGarde(m, f);
  else if (name == "hameauFerme") hameauFerme(m, f);
  else if (name == "hameauMarlborough") hameauMarlborough(m, f);
  else if (name == "grandeGalerieEvolution") audit_evolution::grandeGalerieEvolution(m, f);
  else if (name == "avrayFontaine") avrayFontaine(m, f);
  else if (name == "cloudGate") cloudGate(m, f);
  else if (name == "cloudFronton") cloudFronton(m, f);
  else if (name == "breteuil") breteuil(m, f);
  else if (name == "sevresMusee") sevresMusee(m, f);
  else if (name == "sevresMairie") sevresMairie(m, f);
  else if (name == "chavilleMairie") chavilleMairie(m, f);
  else if (name == "avrayMairie") avrayMairie(m, f);
  else if (name == "cloudRond") cloudRond(m, f);
  else if (name == "cloudReservoir") cloudReservoir(m, f);
  else if (name == "templeTeoChew") templeTeoChew(m, f);
  else if (name == "templeAmour") templeAmour(m, f);
  else if (name == "centreEuropeenJudaisme") centreEuropeenJudaisme(m, f);
  else if (name == "centreCulturelMusulman") centreCulturelMusulman(m, f);
  else if (name == "synagogueLevallois") synagogueLevallois(m, f);
  else if (name == "bourbonGate") bourbonGate(m, f);
  else if (name == "synagogueNazareth") synagogueNazareth(m, f);
  else if (name == "hotelGrandOrient") hotelGrandOrient(m, f);
  else if (name == "ministereCulture") audit_ministere_culture::ministereCulture(m, f);
  else if (name == "pagodeAsiatiqueRouge") pagodeAsiatiqueRouge(m, f);
  else if (name == "bnfEsplanadeDeck") audit_landscape::bnfEsplanadeDeck(m, f);
  else if (name == "squareVertGalant") audit_landscape::squareVertGalant(m, f);
  else if (name == "pavillonLenotre") audit_champs_pavilions::pavillonLenotre(m, f);
  else if (name == "pavillonLaurent") audit_champs_pavilions::pavillonLaurent(m, f);
  else if (name == "pavillonLedoyen") audit_champs_pavilions::pavillonLedoyen(m, f);
  else if (name == "theatreConcorde") audit_champs_pavilions::theatreConcorde(m, f);
  else if (name == "pavillonGabriel") audit_champs_pavilions::pavillonGabriel(m, f);
  else if (name == "egliseSaintPierre") egliseSaintPierre(m, f);
  else if (name == "hallSaintMartin") audit_iron_halls::hallSaintMartin(m, f);
  else if (name == "hallSaintQuentin") audit_iron_halls::hallSaintQuentin(m, f);
  else if (name == "hallSecretan") audit_iron_halls::hallSecretan(m, f);
  else if (name == "egliseSaintMarcel") egliseSaintMarcel(m, f);
  else if (name == "citeRefugeArmeeDuSalut") audit_refuge::citeRefugeArmeeDuSalut(m, f);
  else if (name == "hotelMeridienEtoile") audit_towers::hotelMeridienEtoile(m, f);
  else if (name == "tourHorizons") audit_towers::tourHorizons(m, f);
  else if (name == "egliseTrinite") egliseTrinite(m, f);
  else if (name == "unescoEnclosure") batch2_unesco_enclosure::unescoEnclosure(m, f);
  else if (name == "egliseSuedoise") egliseSuedoise(m, f);
  else if (name == "tourCoupoleFar") batch7_defense::tourCoupoleFar(m, f);
  else if (name == "tourTriangle") batch7_defense::tourTriangle(m, f);
  else if (name == "defenseGreen") batch7_defense::defenseGreen(m, f);
  else if (name == "egliseDanoise") egliseDanoise(m, f);
  else if (name == "egliseBonSecours") egliseBonSecours(m, f);
  else if (name == "marigny") batch6_fronts::marigny(m, f);
  else if (name == "varietes") batch6_fronts::varietes(m, f);
  else if (name == "gymnase") batch6_fronts::gymnase(m, f);
  else if (name == "trianonRochechouart") batch6_fronts::trianonRochechouart(m, f);
  else if (name == "mogador") batch6_fronts::mogador(m, f);
  else if (name == "casinoParis") batch6_fronts::casinoParis(m, f);
  else if (name == "sallePleyel") batch6_fronts::sallePleyel(m, f);
  else if (name == "conseilDoor") batch6_fronts::conseilDoor(m, f);
  else if (name == "quaiOrsay") batch6_fronts::quaiOrsay(m, f);
  else if (name == "museeCernuschi") batch4_hotels::museeCernuschi(m, f);
  else if (name == "museeCamondo") batch4_hotels::museeCamondo(m, f);
  else if (name == "hotelBiron") batch4_hotels::hotelBiron(m, f);
  else if (name == "maisonBalzac") batch4_hotels::maisonBalzac(m, f);
  else if (name == "vieRomantique") batch4_hotels::vieRomantique(m, f);
  else if (name == "museeMoreau") batch4_hotels::museeMoreau(m, f);
  else if (name == "museeBourdelle") batch4_hotels::museeBourdelle(m, f);
  else if (name == "museeZadkine") batch4_hotels::museeZadkine(m, f);
  else if (name == "maisonLaRoche") batch4_hotels::maisonLaRoche(m, f);
  else if (name == "atlantiqueTwinEast") montsud_atlantique::atlantiqueTwinEast(m, f);
  else if (name == "atlantiqueTwinWest") montsud_atlantique::atlantiqueTwinWest(m, f);
  else if (name == "sncfCampus") montsud_atlantique::sncfCampus(m, f);
  else if (name == "sncfCampusCourt") montsud_atlantique::sncfCampusCourt(m, f);
  else if (name == "mercureDrum") montsud_atlantique::mercureDrum(m, f);
  else if (name == "amundiVaugirard") montsud_atlantique::amundiVaugirard(m, f);
  else if (name == "bofillCatalogne") montsud_atlantique::bofillCatalogne(m, f);
  else if (name == "bofillCatalogneSouth") montsud_atlantique::bofillCatalogneSouth(m, f);
  else if (name == "bofillCatalogneGlazed") montsud_atlantique::bofillCatalogneGlazed(m, f);
  else if (name == "canalPasserelleBirkin") canal_saint_martin::canalPasserelleBirkin(m, f);
  else if (name == "canalPasserelleSchneider") canal_saint_martin::canalPasserelleSchneider(m, f);
  else if (name == "canalPasserelleRiva") canal_saint_martin::canalPasserelleRiva(m, f);
  else if (name == "canalPasserelleArletty") canal_saint_martin::canalPasserelleArletty(m, f);
  else if (name == "canalPasserelleMorgan") canal_saint_martin::canalPasserelleMorgan(m, f);
  else if (name == "canalPasserelleVillette") canal_saint_martin::canalPasserelleVillette(m, f);
  else if (name == "canalQuaysMarais") canal_saint_martin::canalQuaysMarais(m, f);
  else if (name == "canalQuaysRecollets") canal_saint_martin::canalQuaysRecollets(m, f);
  else if (name == "canalQuaysCombat") canal_saint_martin::canalQuaysCombat(m, f);
  else if (name == "luxembourgBassin") venues_gardens::luxembourgBassin(m, f);
  else if (name == "luxembourgKiosque") venues_gardens::luxembourgKiosque(m, f);
  else if (name == "tuileriesBassinRond") venues_gardens::tuileriesBassinRond(m, f);
  else if (name == "tuileriesOctogone") venues_gardens::tuileriesOctogone(m, f);
  else if (name == "tuileriesKiosk") venues_gardens::tuileriesKiosk(m, f);
  else if (name == "naumachie") venues_gardens::naumachie(m, f);
  else if (name == "charlieParker") bugs_artworks::charlieParker(m, f);
  else if (name == "vasque") bugs_artworks::vasque(m, f);
  else if (name == "tunisieBooks") bugs_artworks::tunisieBooks(m, f);
  else if (name == "chronos10") bugs_artworks::chronos10(m, f);
  else if (name == "mindAccumulation") bugs_artworks::mindAccumulation(m, f);
  else if (name == "tierraDeMexico") bugs_artworks::tierraDeMexico(m, f);
  else if (name == "rougemontEspaces") bugs_artworks::rougemontEspaces(m, f);
  else if (name == "globeSymbolique") bugs_artworks::globeSymbolique(m, f);
  else if (name == "spheradesWest") bugs_artworks::spheradesWest(m, f);
  else if (name == "spheradesEast") bugs_artworks::spheradesEast(m, f);
  else if (name == "vasqueFloat") bugs_artworks::vasqueFloat(m);
  else if (name == "egliseBillettes") egliseBillettes(m, f);
  else if (name == "templeRencontre") templeRencontre(m, f);
  else if (name == "passagePanoramas") batch6_passages::passagePanoramas(m, f);
  else if (name == "passageJouffroy") batch6_passages::passageJouffroy(m, f);
  else if (name == "galerieVivienne") batch6_passages::galerieVivienne(m, f);
  else if (name == "arenesWestWall") batch6_arenes_wall::arenesWestWall(m, f);
  else if (name == "citeMusique") batch6_cite::citeMusique(m, f);
  else if (name == "lechevallierBust") lechevallierBust(m, f);
  else if (name == "jauresPuteaux") jauresPuteaux(m, f);
  else if (name == "versaillesNeptune") versaillesNeptune(m, f);
  else if (name == "versaillesFontaineSaintLouis") versaillesFontaineSaintLouis(m, f);
  else if (name == "versaillesParterreMidi") versaillesParterreMidi(m, f);
  else if (name == "versaillesParterreNord") versaillesParterreNord(m, f);
  else if (name == "versaillesTheatreEau") versaillesTheatreEau(m, f);
  else if (name == "versaillesEnfantsDores") versaillesEnfantsDores(m, f);
  else if (name == "versaillesTroisFontaines") versaillesTroisFontaines(m, f);
  else if (name == "versaillesBassinDomes") versaillesBassinDomes(m, f);
  else if (name == "versaillesObeliscBasin") versaillesObeliscBasin(m, f);
  else if (name == "versaillesBassinDauphin") versaillesBassinDauphin(m, f);
  else if (name == "versaillesBassinFranceTriomphante") versaillesBassinFranceTriomphante(m, f);
  else if (name == "versaillesRimPlatFond") versaillesRimPlatFond(m, f);
  else if (name == "versaillesRimFerACheval") versaillesRimFerACheval(m, f);
  else if (name == "versaillesRimTrefle") versaillesRimTrefle(m, f);
  else if (name == "versaillesRimPetiteGerbe") versaillesRimPetiteGerbe(m, f);
  else if (name == "versaillesRimLaocoon") versaillesRimLaocoon(m, f);
  else if (name == "versaillesFontaineEnfantsOiseaux") versaillesFontaineEnfantsOiseaux(m, f);
  else if (name == "versaillesFontaineEnfantsPoissons") versaillesFontaineEnfantsPoissons(m, f);
  else if (name == "versaillesFontaineAmour") versaillesFontaineAmour(m, f);
  else if (name == "versaillesPavillonFrancais") versaillesPavillonFrancais(m, f);
  else if (name == "versaillesPavillonFrais") versaillesPavillonFrais(m, f);
  else if (name == "versaillesBuffetEau") versaillesBuffetEau(m, f);
  else if (name == "versaillesGrandeEcurie") versaillesGrandeEcurie(m, f);
  else if (name == "versaillesPetiteEcurie") versaillesPetiteEcurie(m, f);
  else if (name == "versaillesEcuriesReine") versaillesEcuriesReine(m, f);
  else if (name == "versaillesRecollets") versaillesRecollets(m, f);
  else if (name == "versaillesGrandCommunPlan") versaillesGrandCommunPlan(m, f);
  else if (name == "versaillesChancellerie") versaillesChancellerie(m, f);
  else if (name == "versaillesGuerreMarine") versaillesGuerreMarine(m, f);
  else if (name == "versaillesAffairesEtrangeres") versaillesAffairesEtrangeres(m, f);
  else if (name == "versaillesChefferieGenie") versaillesChefferieGenie(m, f);
  else if (name == "versaillesJeuDePaume") versaillesJeuDePaume(m, f);
  else if (name == "versaillesHotelDeVille") versaillesHotelDeVille(m, f);
  else if (name == "versaillesMinistres") versaillesMinistres(m, f);
  else if (name == "versaillesGrandCommun") versaillesGrandCommun(m, f);
  else if (name == "versaillesReservoirs") versaillesReservoirs(m, f);
  else if (name == "versaillesMontansier") versaillesMontansier(m, f);
  else if (name == "versaillesSaintLouis") versaillesSaintLouis(m, f);
  else if (name == "versaillesNotreDame") versaillesNotreDame(m, f);
  else if (name == "brassensHalls") brassensHalls(m, f);
  else if (name == "closHut") closHut(m, f);
  else if (name == "brassensAmphi") brassensAmphi(m, f);
  else if (name == "bagatelleRocher") bagatelleRocher(m, f);
  else if (name == "kahnVillage") kahnVillage(m, f);
  else if (name == "kahnSerre") kahnSerre(m, f);
  else if (name == "billancourtParasols") billancourtParasols(m, f);
  else if (name == "cloudCascade") cloudCascade(m, f);
  else if (name == "cloudBasins") cloudBasins(m, f);
  else if (name == "cloudGrandJet") cloudGrandJet(m, f);
  else if (name == "bellevilleCascade") bellevilleCascade(m, f);
  else if (name == "bellevilleBelvedere") bellevilleBelvedere(m, f);
  else if (name == "bellevilleVines") bellevilleVines(m, f);
  else if (name == "batignollesRocks") batignollesRocks(m, f);
  else if (name == "batignollesKiosk") batignollesKiosk(m, f);
  else if (name == "serresAuteuil") serresAuteuil(m, f);
  else if (name == "acclimVoliere") acclimVoliere(m, f);
  else if (name == "acclimSeoul") acclimSeoul(m, f);
  else if (name == "acclimRocher") acclimRocher(m, f);
  else if (name == "versaillesPointDuJour") versaillesPointDuJour(m, f);
  else if (name == "versaillesFontaineDuSoir") versaillesFontaineDuSoir(m, f);
  else if (name == "versaillesCouronnes") versaillesCouronnes(m, f);
  else if (name == "versaillesCouronnesOuest") versaillesCouronnesOuest(m, f);
  else if (name == "signauxLumineux") signauxLumineux(m, f);
  else if (name == "slatSerra") slatSerra(m, f);
  else if (name == "burenCarrefour") burenCarrefour(m, f);
  else if (name == "burenRonde") burenRonde(m, f);
  else if (name == "utsurohiMiyawaki") utsurohiMiyawaki(m, f);
  else if (name == "cheminees") cheminees(m, f);
  else if (name == "voitureLampadaireBufalino") voitureLampadaireBufalino(m, f);
  else if (name == "pointCroissance") pointCroissance(m, f);
  else if (name == "defonce") defonce(m, f);
  else if (name == "defenseToscano") defenseToscano(m, f);
  else if (name == "defenseMiro") defenseMiro(m, f);
  else if (name == "defensePouvreau") defensePouvreau(m, f);
  else if (name == "defenseLieuxDuCorps") defenseLieuxDuCorps(m, f);
  else if (name == "defenseHercules") defenseHercules(m, f);
  else if (name == "defenseDameLune") defenseDameLune(m, f);
  else if (name == "defenseTerreDerbre") defenseTerreDerbre(m, f);
  else if (name == "defenseGrenouille") defenseGrenouille(m, f);
  else if (name == "defenseOphelie") defenseOphelie(m, f);
  else if (name == "defenseDanse") defenseDanse(m, f);
  else if (name == "defenseSomnambule") defenseSomnambule(m, f);
  else if (name == "defenseHommesCite") defenseHommesCite(m, f);
  else if (name == "defenseCorolles") defenseCorolles(m, f);
  else if (name == "defenseDialogue") defenseDialogue(m, f);
  else if (name == "venetLignes") venetLignes(m, f);
  else if (name == "sculpteurDeNuages") sculpteurDeNuages(m, f);
  else if (name == "tracesDeNosPeres") tracesDeNosPeres(m, f);
  else if (name == "afterOlympia") afterOlympia(m, f);
  else if (name == "cubeSphereGold") cubeSphereGold(m, f);
  else if (name == "bc1Jakober") bc1Jakober(m, f);
  else if (name == "bancPublic") bancPublic(m, f);
  else if (name == "nympheasPhilolaos") nympheasPhilolaos(m, f);
  else if (name == "oiseauMecanique") oiseauMecanique(m, f);
  else if (name == "versaillesFontaineQuatrePaves") versaillesFontaineQuatrePaves(m, f);
  else if (name == "oiseauJaz") oiseauJaz(m, f);
  else if (name == "perronetStatue") perronetStatue(m, f);
  else if (name == "perspectiveKaravan") perspectiveKaravan(m, f);
  else if (name == "beaugrenellePont") batch3_malls::beaugrenellePont(m, f);
  else if (name == "beaugrenelleMagnetic") batch3_malls::beaugrenelleMagnetic(m, f);
  else if (name == "beaugrenelleLinois") batch3_malls::beaugrenelleLinois(m, f);
  else if (name == "grandEcran") batch3_malls::grandEcran(m, f);
  else if (name == "gaulleCourbevoie") gaulleCourbevoie(m, f);
  else if (name == "martyrsResistance") martyrsResistance(m, f);
  else if (name == "gaullePuteaux") gaullePuteaux(m, f);
  else if (name == "templeSaintPaulMontmartre") templeSaintPaulMontmartre(m, f);
  else if (name == "ircamTower") batch7_institutes::ircamTower(m, f);
  else if (name == "institutOceano") batch7_institutes::institutOceano(m, f);
  else if (name == "institutArt") batch7_institutes::institutArt(m, f);
  else if (name == "chaiseRouge") chaiseRouge(m, f);
  else if (name == "totemCastelbajac") totemCastelbajac(m, f);
  else if (name == "templePlaisance") templePlaisance(m, f);
  else if (name == "templePetiteEtoile") templePetiteEtoile(m, f);
  else if (name == "versaillesColonnade") versaillesColonnade(m, f);
  else if (name == "theLink") theLink(m, f);
  else if (name == "trinity") trinity(m, f);
  else if (name == "templeNeuilly") templeNeuilly(m, f);
  else if (name == "templeFoyerAme") templeFoyerAme(m, f);
  else if (name == "templeLuxembourg") templeLuxembourg(m, f);
  else if (name == "fondationCartier") batch1_cartier::fondationCartier(m, f);
  else if (name == "lariboisiereGallery") batch1_hospitals::lariboisiereGallery(m, f);
  else if (name == "hegpGlass") batch1_hospitals::hegpGlass(m, f);
  else if (name == "ensErnests") batch1_hospitals::ensErnests(m, f);
  else if (name == "saintGobain") saintGobain(m, f);
  else if (name == "majunga") majunga(m, f);
  else if (name == "chapeauEve") batch3_parks::chapeauEve(m, f);
  else if (name == "eoleCourts") batch3_parks::eoleCourts(m, f);
  else if (name == "lambertJet") batch3_parks::lambertJet(m, f);
  else if (name == "legallObelisk") batch3_parks::legallObelisk(m, f);
  else if (name == "rochersDansLeCiel") batch3_parks::rochersDansLeCiel(m, f);
  else if (name == "templeKiosk") batch3_parks::templeKiosk(m, f);
  else if (name == "templeRocher") batch3_parks::templeRocher(m, f);
  else if (name == "hekla") hekla(m, f);
  else if (name == "granite") granite(m, f);
  else if (name == "carpeDiem") carpeDiem(m, f);
  else if (name == "villetteDragon") batch1_parks::villetteDragon(m, f);
  else if (name == "ranelaghManege") batch1_parks::ranelaghManege(m, f);
  else if (name == "ranelaghKiosk") batch1_parks::ranelaghKiosk(m, f);
  else if (name == "montsourisCascade") batch1_parks::montsourisCascade(m, f);
  else if (name == "mireDuSud") batch1_parks::mireDuSud(m, f);
  else if (name == "gloriette") batch1_parks::gloriette(m, f);
  else if (name == "citroenJets") batch1_parks::citroenJets(m, f);
  else if (name == "citroenBallon") batch1_parks::citroenBallon(m, f);
  else if (name == "buttesGrotto") batch1_parks::buttesGrotto(m, f);
  else if (name == "brassensBullWest") batch1_parks::bull(m, f);
  else if (name == "brassensBullEast") batch1_parks::bull(m, f);
  else if (name == "brassensBelfry") batch1_parks::brassensBelfry(m, f);
  else if (name == "bercyRails") batch1_parks::bercyRails(m, f);
  else if (name == "acclimKiosk") batch1_parks::ranelaghKiosk(m, f);
  else if (name == "tourCoupole") tourCoupole(m, f);
  else if (name == "tourAlto") tourAlto(m, f);
  else if (name == "templeBatignolles") templeBatignolles(m, f);
  else if (name == "templeBelleville") templeBelleville(m, f);
  else if (name == "monceauGateCourcelles") batch1_parks::parkGate(m, f);
  else if (name == "monceauGateVanDyck") batch1_parks::parkGate(m, f);
  else if (name == "monceauGateRuysdael") batch1_parks::parkGate(m, f);
  else if (name == "monceauGateVelasquez") batch1_parks::parkGate(m, f);
  else if (name == "monceauBridge") batch1_parks::monceauBridge(m, f);
  else if (name == "monceauArcade") batch1_parks::monceauArcade(m, f);
  else if (name == "monceauPyramid") batch1_parks::monceauPyramid(m, f);
  else if (name == "tourFirst") tourFirst(m, f);
  else if (name == "malakoffSlab") batch12_buildings::malakoffSlab(m, f);
  else if (name == "palatino") batch12_buildings::palatino(m, f);
  else if (name == "perretFranklin") batch12_buildings::perretFranklin(m, f);
  else if (name == "boisLePretre") batch11_buildings::boisLePretre(m, f);
  else if (name == "woodUp") batch11_buildings::woodUp(m, f);
  else if (name == "heronBuilding") batch11_buildings::heronBuilding(m, f);
  else if (name == "fondationEtatsUnis") batch11_buildings::fondationEtatsUnis(m, f);
  else if (name == "archivesParis") batch11_buildings::archivesParis(m, f);
  else if (name == "usineElevatrice") batch11_buildings::usineElevatrice(m, f);
  else if (name == "chateauEauMontmartre") batch11_buildings::chateauEauMontmartre(m, f);
  else if (name == "montsudVaugirardSlab") batch11_buildings::vaugirardSlab(m, f);
  else if (name == "gareMontparnasseSlab") batch11_buildings::gareMontparnasseSlab(m, f);
  else if (name == "mouchotte") batch11_buildings::mouchotte(m, f);
  else if (name == "tourMattei") batch9_photo_towers::tourMattei(m, f);
  else if (name == "tourMirabeau") batch9_photo_towers::tourMirabeau(m, f);
  else if (name == "hautMesnil") batch9_photo_towers::hautMesnil(m, f);
  else if (name == "superMontparnasse") batch9_photo_towers::superMontparnasse(m, f);
  else if (name == "tourSequana") batch9_towers::tourSequana(m, f);
  else if (name == "tourVandrezanne") batch9_towers::tourVandrezanne(m, f);
  else if (name == "tourItalie37") batch9_towers::tourItalie37(m, f);
  else if (name == "tourMercuriales") batch9_towers::tourMercuriales(m, f);
  else if (name == "tourAlbert") batch9_towers::tourAlbert(m, f);
  else if (name == "superChapelle") batch9_towers::superChapelle(m, f);
  else if (name == "pullmanMontparnasse") batch9_towers::pullmanMontparnasse(m, f);
  else if (name == "templeAnnonciation") templeAnnonciation(m, f);
  else if (name == "templePentemont") templePentemont(m, f);
  else if (name == "templeRedemption") templeRedemption(m, f);
  else if (name == "templeSaintEsprit") templeSaintEsprit(m, f);
  else if (name == "templeEtoile") templeEtoile(m, f);
  else if (name == "fetesGrey") fetes::fetesGrey(m, f);
  else if (name == "fetesCream19") fetes::fetesCream19(m, f);
  else if (name == "fetesCream18") fetes::fetesCream18(m, f);
  else if (name == "fetesCream17") fetes::fetesCream17(m, f);
  else if (name == "fetesCream16") fetes::fetesCream16(m, f);
  else if (name == "fetesCream15") fetes::fetesCream15(m, f);
  else if (name == "fetesOuest") fetes::fetesOuest(m, f);
  else if (name == "fetesNord") fetes::fetesNord(m, f);
  else if (name == "tourFetes") fetes::tourFetes(m, f);
  else if (name == "tourVandrezanne2") batch10_towers::tourVandrezanne2(m, f);
  else if (name == "tourQuaiSeine") batch10_towers::tourQuaiSeine(m, f);
  else if (name == "tourBred") batch10_towers::tourBred(m, f);
  else if (name == "tourBlanqui") batch10_towers::tourBlanqui(m, f);
  else if (name == "marriottRiveGauche") batch10_towers::marriottRiveGauche(m, f);
  else if (name == "versaillesGrandTrianon") versaillesGrandTrianon(m, f);
  else if (name == "coeurDefense") coeurDefense(m, f);
  else if (name == "engieT1") engieT1(m, f);
  else if (name == "cb21") cb21(m, f);
  else if (name == "avrayEglise") avrayEglise(m, f);
  else if (name == "tourD2") tourD2(m, f);
  else if (name == "austerlitzCap") austerlitzCap(m, f);
  else if (name == "terrePlein") terrePlein(m, f);
  else if (name == "saintSulpice") saintSulpice(m, f);
  else if (name == "oratoireDuLouvre") oratoireDuLouvre(m, f);
  else if (name == "egliseAmericaine") egliseAmericaine(m, f);
  else if (name == "baptisteLille") baptisteLille(m, f);
  else if (name == "christuskirche") christuskirche(m, f);
  else if (name == "egliseBethanie") egliseBethanie(m, f);
  else if (name == "egliseAscension") egliseAscension(m, f);
  else if (name == "egliseAdventisteBineau") egliseAdventisteBineau(m, f);
  else if (name == "galeriesLafayette") galeriesLafayette(m, f);
  else if (name == "bourseCommerce") bourseCommerce(m, f);
  else if (name == "luxembourgPalace") luxembourgPalace(m, f);
  else if (name == "pantheonFull") pantheonFull(m, f);
  else if (name == "petitPalais") petitPalais(m, f);
  else if (name == "carrouselArch") carrouselArch(m, f);
  else if (name == "porteSaintDenis") porteSaintDenis(m, f);
  else if (name == "porteSaintMartin") porteSaintMartin(m, f);
  else if (name == "grandPalais") grandPalais(m, f);
  else if (name == "museeOrsay") museeOrsay(m, f);
  else if (name == "invalides") invalides(m, f);
  else if (name == "palaceOfFineArts_3301_lyon") palaceOfFineArts_3301_lyon(m, f);
  else if (name == "cityHall") cityHall(m, f);
  else if (name == "deYoungMuseum") deYoungMuseum(m, f);
  else if (name == "columbusTower_916_kearny") columbusTower_916_kearny(m, f);
  else if (name == "sacreCoeurFull") sacreCoeurFull(m, f);
  else if (name == "conservatoryGlasshouse") conservatoryGlasshouse(m, f);
  else if (name == "legionOfHonor") legionOfHonor(m, f);
  else if (name == "alcatrazCellhouse") alcatrazCellhouse(m, f);
  else if (name == "missionDoloresBasilica") missionDoloresBasilica(m, f);
  else if (name == "notreDameFull") notreDameFull(m, f);
  else if (name == "palaisGarnier") palaisGarnier(m, f);
  else if (name == "arcDeTriomphe") arcDeTriomphe(m, f);
  else if (name == "moulinRouge") moulinRouge(m, f);
  else if (name == "operaBastille") operaBastille(m, f);
  else if (name == "goldenGateBridgeNear") goldenGateBridgeNear(m, f);
  else if (name == "goldenGateBridge") goldenGateBridge(m, f);
  else if (name == "saintEustache") saintEustache(m, f);
  else if (name == "bayBridge") bayBridge(m, f);
  else if (name == "bayBridgeNear") bayBridgeNear(m, f);
  else if (name == "conciergerie") conciergerie(m);
  else if (name == "invalidesDome") invalidesDome(m);
  else if (name == "parisCivic") {
    if (fit["kit"].type == Json::Obj) { const KitArgs ka = kitArgsFromJson(fit["kit"]); parisCivic(m, f, &ka); } else parisCivic(m, f);
  } else if (name == "towerSpec") {
    auto face = [](FaceKind k, Rgb wall) { TowerFace t; t.kind = k; t.wall = wall; return t; };
    TowerSpec sp; sp.height = 60;
    BaseSpec b; b.height = 5; b.face = face(FaceKind::punched, {0.7, 0.65, 0.6}); b.face.glass = Rgb{0.2, 0.22, 0.26}; b.face.floor = 4.5; b.face.pitch = 3; b.face.solid = 0.5;
    b.canopy = BaseSpec::Canopy{1.5, {0.2, 0.2, 0.22}};
    sp.base = b;
    Tier t1; t1.to = 0.5; t1.face = face(FaceKind::xbrace, {0.5, 0.5, 0.55}); t1.face.glass = Rgb{0.2, 0.25, 0.3}; t1.face.floor = 3.6; t1.face.brace = 4;
    TierCornice tc; tc.depth = 0.6; tc.height = 0.5; t1.cornice = tc;
    Tier t2; t2.to = 1; t2.inset = 3; t2.face = face(FaceKind::fins, {0.8, 0.8, 0.78}); t2.face.glass = Rgb{0.2, 0.25, 0.3}; t2.face.floor = 3.6; t2.face.pitch = 2.5;
    t2.face.solid = 0.4; t2.face.depth = 0.4; t2.face.continuous = true;
    sp.tiers = {t1, t2};
    CornicePlace cp; cp.at = 0.3; cp.depth = 0.5; sp.cornices = {cp};
    Crown c;
    if (f.ring && f.ring->size() == 4) { c.kind = "sawtooth"; c.height = 2; c.pitch = 3; c.colour = Rgb{0.4, 0.4, 0.42}; sp.penthouse = 2; }
    else { c.kind = "balustrade"; c.height = 1; c.pier = true; c.colour = Rgb{0.7, 0.7, 0.7}; sp.penthouse = 0; }
    sp.crown = c;
    tower(m, f, sp);
  }
  else if (sf_recipe_rows::has(name)) sf_recipe_rows::build(name, m, f);  // generated: port/tools/gen-recipe-rows.ts
  else if (sf_facade_rows::has(name)) sf_facade_rows::build(name, m, f);  // generated: port/tools/gen-facade-rows.ts
  else if (sf_piers_ts::has(name)) sf_piers_ts::build(name, m, f);  // piers.ts
  else if (sf_batch_1006::has(name)) sf_batch_1006::build(name, m, f);  // batch-1006.ts (owner list 2026-10-06)
  else if (sf_painted_ladies_ts::has(name)) sf_painted_ladies_ts::build(name, m, f);  // painted-ladies.ts
  else if (sf_church_ts::has(name)) sf_church_ts::build(name, m, f);
  else if (sf_market_fidi_rest_ts::has(name)) sf_market_fidi_rest_ts::build(name, m, f);
  else if (sf_pier39_ts::has(name)) sf_pier39_ts::build(name, m, f);
  else if (sf_wharf_shops_ts::has(name)) sf_wharf_shops_ts::build(name, m, f);  // wharf-shops.ts (sfW20)
  else if (sf_wharf_carnival_ts::has(name)) sf_wharf_carnival_ts::build(name, m, f);  // wharf-carnival.ts (sfW20)
  else if (sf_wharf_landside_ts::has(name)) sf_wharf_landside_ts::build(name, m, f);  // wharf-landside.ts (sfW20)
  else if (sf_small_b4_ts::has(name)) sf_small_b4_ts::build(name, m, f);
  else if (sf_towers_extra_ts::has(name)) sf_towers_extra_ts::build(name, m, f);
  else if (sf_foundry_ag_ts::has(name)) sf_foundry_ag_ts::build(name, m, f);
  else if (sf_prominent_ts::has(name)) sf_prominent_ts::build(name, m, f);
  else if (sf_harrison_wf_rows_ts::has(name)) sf_harrison_wf_rows_ts::build(name, m, f);  // harrison-waterfront.ts
  else if (sf_market_upper_rows_ts::has(name)) sf_market_upper_rows_ts::build(name, m, f);  // market-upper.ts
  else if (sf_market_west_rows_ts::has(name)) sf_market_west_rows_ts::build(name, m, f);  // districts/market-west.ts
  else if (sf_embarcadero_south_rows_ts::has(name)) sf_embarcadero_south_rows_ts::build(name, m, f);  // embarcadero-south.ts
  else if (sf_hospitals_rows_ts::has(name)) sf_hospitals_rows_ts::build(name, m, f);  // hospitals.ts
  else if (sf_union_square_rows_ts::has(name)) sf_union_square_rows_ts::build(name, m, f);  // districts/union-square.ts
  else if (sf_union_square_ts::has(name)) sf_union_square_ts::build(name, m, f);  // districts/union-square.ts custom builders (sfP20)
  else if (sf_market_east_ts::has(name)) sf_market_east_ts::build(name, m, f);  // districts/market-east.ts custom builders (sfP20)
  else if (sf_pier39_style_ts::has(name)) sf_pier39_style_ts::build(name, m, f);  // pier39-style.ts FlyerKiosk (sfP20)
  else if (sf_downtown_t4_ts::has(name)) sf_downtown_t4_ts::build(name, m, f);  // downtown-t4.ts
  else if (sf_churches_5_ts::has(name)) sf_churches_5_ts::build(name, m, f);
  else if (sf_civic_6_ts::has(name)) sf_civic_6_ts::build(name, m, f);
  else if (sf_kit_churches_ts::has(name)) sf_kit_churches_ts::build(name, m, f);  // kit-demo.ts church rows
  else if (sf_ring_tower_ts::has(name)) sf_ring_tower_ts::build(name, m, f);  // ring-tower.ts
  else if (sf_speaker_towers_ts::has(name)) sf_speaker_towers_ts::build(name, m, f);  // speaker-towers.ts
  else if (sf_bart_plazas_ts::has(name)) sf_bart_plazas_ts::build(name, m, f);  // bart-plazas.ts
  else if (sf_classical_column_ts::has(name)) sf_classical_column_ts::build(name, m, f);  // kit-demo.ts classicalColumn rows
  else if (sf_b6_ts::has(name)) sf_b6_ts::build(name, m, f);  // sfB6 families (sf_b6.hpp)
  else if (geo::lmt16_dispatch::has(name)) geo::lmt16_dispatch::build(name, m, f);  // lmT16 SF long tail (sf_lmt16.hpp)
  else if (geo::lmt22::has(name)) geo::lmt22::build(name, m, f);  // lmT22 SF (sf_lmt22.hpp)
  else if (geo::spb::has(name)) geo::spb::build(name, m, f);  // lmSPb SF showpieces (sf_showpieces_b.hpp)
  else if (geo::spc::has(name)) geo::spc::build(name, m, f);  // lmT32 SF showpieces (sf_showpieces_c.hpp)
  else if (geo::lmt32::has(name)) geo::lmt32::build(name, m, f);  // lmT32 Paris (paris_lmt32.hpp)
  else if (geo::spa::has(name)) geo::spa::build(name, m, f);  // lmSPa SF showpieces (sf_showpieces_a.hpp)
  else if (geo::lmt23::has(name)) geo::lmt23::build(name, m, f);  // lmT23 SF (sf_lmt23.hpp)
  else if (geo::lmt20::has(name)) geo::lmt20::build(name, m, f);  // lmT20 notable.ts (sf_lmt20.hpp)
  else if (geo::lmt21::has(name)) geo::lmt21::build(name, m, f);  // lmT21 (sf_lmt21.hpp)
  else if (geo::lmt13::has(name)) geo::lmt13::build(name, m, f);  // lmT13 notable.ts (sf_lmt13.hpp)
  else if (sf_s21::has(name)) sf_s21::build(name, m, f);  // sfS21: art/park-sights/memorials/modern-pieces (sf_s21.hpp)
  else if (sf_flower_gardens_ts::has(name)) sf_flower_gardens_ts::build(name, m, f);  // flower-gardens.ts gardenBuilder rows
  else if (sf_tower_rows::has(name)) sf_tower_rows::build(name, m, f);  // generated: port/tools/gen-tower-rows.ts
  else if (paris_tower_rows::has(name)) paris_tower_rows::build(name, m, f);  // generated: CITY=paris port/tools/gen-tower-rows.ts
  else if (lma22::has(name)) lma22::build(name, m, f);  // lmA22: paris_lma22.hpp
  else if (lmg22::has(name)) lmg22::build(name, m, f);  // lmG22: paris_lmg22.hpp
  else if (lmq21::has(name)) lmq21::build(name, m, f);  // lmQ21: paris_lmq21.hpp
  else if (lmpc::has(name)) lmpc::build(name, m, f);  // lmPC: lmpc.hpp (polygon-clipping builders)
  else if (lmr21::has(name)) lmr21::build(name, m, f);  // lmR21: paris_lmr21.hpp
  else if (lmt7::has(name)) lmt7::build(name, m, f);  // lmT7: paris_lmt7.hpp
  else if (lmt8::has(name)) lmt8::build(name, m, f);  // lmT8: paris_lmt8.hpp
  else if (lmt12::has(name)) lmt12::build(name, m, f);  // lmT12: paris_lmt12.hpp
  else if (lmt12b::has(name)) lmt12b::build(name, m, f);  // lmT12b: paris_lmt12b.hpp
  else if (lmt4::has(name)) lmt4::build(name, m, f);  // lmT4: paris_lmt4.hpp
  else if (lmt3_dispatch::has(name)) lmt3_dispatch::build(name, m, f);  // lmT3: paris_lmt3.hpp
  else if (lmt14_dispatch::has(name)) lmt14_dispatch::build(name, m, f);  // lmT14: paris_lmt14.hpp
  else if (lmt15::has(name)) lmt15::build(name, m, f);  // lmT15: paris_lmt15.hpp
  else if (sf_lmt17::has(name)) sf_lmt17::build(name, m, f);  // lmT17: sf_lmt17.hpp
  else if (lmf5::has(name)) lmf5::build(name, m, f);  // lmF5: sf_lmf5.hpp
  else if (lmf8::has(name)) lmf8::build(name, m, f);  // lmF8: paris_lmf8.hpp
  else if (name == "parisRecipe") { const Json& k = fit["kit"]; lmf8::parisRecipe(m, f, k.type == Json::Obj ? &k : nullptr); }  // lmF8
  else if (name == "wallFountain") { const Json& k = fit["kit"]; const bool ob = k.type == Json::Obj; lmf5_wf::wallFountain(m, f, ob && k.has("kind") && k["kind"].type == Json::Str ? k["kind"].s : std::string("niche"), ob && k.has("p") && k["p"].type == Json::Num ? k["p"].n : 1.0); }  // lmF5: paris_lmf5_wall_fountain.hpp
  else if (lmt18::has(name)) lmt18::build(name, m, f);  // lmT18: paris_lmt18.hpp
  else if (geo::lmt25::has(name)) geo::lmt25::build(name, m, f);  // lmT25 Paris (paris_lmt25.hpp)
  else if (geo::lmt27::has(name)) geo::lmt27::build(name, m, f);  // lmT27 SF (sf_lmt27.hpp)
  else if (geo::lmt30::has(name)) geo::lmt30::build(name, m, f);  // lmT30 Paris long tail (paris_lmt30.hpp)
  else if (geo::lmt29::has(name)) geo::lmt29::build(name, m, f);  // lmT29 Paris long tail (paris_lmt29.hpp)
  else if (geo::lmf4::has(name)) geo::lmf4::build(name, m, f);  // lmF4 (paris_lmf4.hpp)
  else if (geo::lmf6::has(name)) geo::lmf6::build(name, m, f);  // lmF6 (paris_lmf6.hpp)
  else if (geo::lmf11::has(name)) geo::lmf11::build(name, m, f);  // lmF11 (paris_lmf11.hpp)
  else if (geo::lmt31::has(name)) geo::lmt31::build(name, m, f);  // lmT31 Paris churches and monuments (paris_lmt31.hpp)
  else if (geo::lmt28::has(name)) geo::lmt28::build(name, m, f);  // lmT28 Paris big venues (paris_lmt28.hpp)
  else if (lmt19::has(name)) lmt19::build(name, m, f);  // lmT19: paris_lmt19.hpp
  else if (lmt6_dispatch::has(name)) lmt6_dispatch::build(name, m, f);  // lmT6: paris_lmt6.hpp
  else if (lmt2_dispatch::has(name)) lmt2_dispatch::build(name, m, f);  // lmT2: sf_lmt2.hpp
  else if (lmt9_dispatch::has(name)) lmt9_dispatch::build(name, m, f);  // lmT9: sf_lmt9.hpp
  else if (lmt1::has(name)) lmt1::build(name, m, f);  // lmT1: sf_lmt1.hpp
  else if (lmsc_windmills::has(name)) lmsc_windmills::build(name, m, f);  // lmSC: sf_lmsc_windmills.hpp
  else if (lmt10_dispatch::has(name)) lmt10_dispatch::build(name, m, f);  // lmT10: sf_lmt10.hpp
  else if (lmt5::has(name)) lmt5::build(name, m, f);  // lmT5: sf_lmt5.hpp
  else if (paris_d3_rows::has(name)) paris_d3_rows::build(name, m, f);  // generated: port/tools/gen-d3-rows.ts
  else { std::printf("unknown landmark %s\n", name.c_str()); std::exit(2); }
}

static double terrain(double x, double z) { return 4 + 0.03 * x - 0.02 * z + 1.5 * std::sin(x * 0.05) + 0.8 * std::cos(z * 0.07); }

static Json jStrip(const Fit& f) {
  Json o = Json::object();
  o.set("hx", f.hx); o.set("hz", f.hz); o.set("height", f.height);
  o.set("ring", f.ring ? jRing(*f.ring) : Json());
  if (f.holes) { Json h = Json::array(); for (auto& r : *f.holes) h.push(jRing(r)); o.set("holes", h); } else o.set("holes", Json());
  o.set("grade", f.grade ? Json(*f.grade) : Json());
  o.set("baseY", f.baseY ? Json(*f.baseY) : Json());
  if (f.bare) { Json b = Json::array(); for (auto& p : *f.bare) b.push(jP(p)); o.set("bare", b); } else o.set("bare", Json());
  return o;
}
static std::vector<double> worldOf(const Placement& p, const MeshBuilder& mb) {
  std::vector<double> w;
  for (size_t i = 0; i < mb.positions.size(); i += 3) { const V3 q = worldPosition(p, mb.positions[i], mb.positions[i + 1], mb.positions[i + 2]); w.insert(w.end(), q.begin(), q.end()); }
  return w;
}
static std::string runPlace(const Json& c) {
  const Json &e = c["entry"], &in = c["in"];
  EntryPlace E;
  if (e.has("front")) E.front = nv(e["front"]);
  E.exactFront = e.has("exactFront") && e["exactFront"].b;
  if (e.has("rotateDeg")) E.rotateDeg = nv(e["rotateDeg"]);
  if (e.has("size")) E.size = std::array<double, 2>{nv(e["size"][0]), nv(e["size"][1])};
  if (e.has("height")) E.height = nv(e["height"]);
  if (e.has("offset")) E.offset = V(e["offset"]);
  if (e.has("scale")) E.scale = nv(e["scale"]);
  if (e.has("inset")) E.inset = nv(e["inset"]);
  if (e.has("baseY")) E.baseY = nv(e["baseY"]);
  if (e.has("bare")) for (size_t i = 0; i < e["bare"].size(); i++) E.bare.push_back(nv(e["bare"][i]));
  PlaceInput I;
  if (in.has("ring")) I.ring = toRing(in["ring"]);
  I.isUnion = in.has("isUnion") && in["isUnion"].b;
  if (in.has("buildingHeight")) I.buildingHeight = nv(in["buildingHeight"]);
  if (in.has("holes")) { std::vector<Ring> hs; for (size_t i = 0; i < in["holes"].size(); i++) hs.push_back(toRing(in["holes"][i])); I.holes = hs; }
  if (in.has("pointX")) I.pointX = nv(in["pointX"]);
  if (in.has("pointZ")) I.pointZ = nv(in["pointZ"]);
  I.atPoint = in.has("atPoint") && in["atPoint"].b;
  const Placement p = placeLandmark(E, I, terrain);
  const Json& o = c["out"];
  Json got = Json::object();
  got.set("cx", p.cx); got.set("cz", p.cz); got.set("rotation", p.rotation); got.set("y", p.y);
  got.set("fit", jStrip(p.fit)); got.set("built", jStrip(p.built)); got.set("under", jRing(p.under));
  std::string d = jsonDiff(o, got, EPS, "out");
  if (!d.empty()) return d;
  const double pr[4][2] = {{0, 0}, {3, -2}, {-5.5, 4}, {12, 12}};
  for (int k = 0; k < 4; k++) {
    Json pj = Json::object();
    pj.set("groundAt", p.fit.groundAt(pr[k][0], pr[k][1]));
    const P2 l = p.fit.toLocal(pr[k][0] + p.cx + p.ox, pr[k][1] + p.cz + p.oz);
    pj.set("toLocal", jP(l));
    d = jsonDiff(c["probes"][k], pj, EPS, "probes[" + std::to_string(k) + "]");
    if (!d.empty()) return d;
  }
  MeshBuilder m; flamelHouse(m, p.built);
  if (!(d = cmpMesh(c["mesh"], m)).empty()) return "flamel mesh " + d;
  if (!(d = cmpStream("world", c["world"], worldOf(p, m))).empty()) return d;
  if (!numEq(c["height"].num(), modelHeight(m), EPS)) return "modelHeight";
  MeshBuilder mc; coitTower(mc, &p.built);
  if (!(d = cmpMesh(c["meshCoit"], mc)).empty()) return "coit mesh " + d;
  if (!(d = cmpStream("worldCoit", c["worldCoit"], worldOf(p, mc))).empty()) return d;
  return "";
}

int main(int argc, char** argv) {
  const bool blankCount = std::getenv("BLANK_COUNT") != nullptr;   // (port) how many walls of which buildings get blank_wall.hpp: names and fits are enough, no mesh
  tune::apply({{"tower.TOWER_SHEETS", 0}, {"blank_wall.BW_ON", blankCount ? 1.0 : 0.0}});   // (curtain walls of flat strips, as the old game has them)
  std::ifstream f(argc > 1 ? argv[1] : "port/golden/out/landmarks.jsonl");
  if (!f) { std::fprintf(stderr, "no golden file\n"); return 2; }
  std::string line;
  std::map<std::string, std::pair<int, int>> tally;  // kind -> (cases, failed)
  int cases = 0, failed = 0;
  size_t verts = 0;
  while (std::getline(f, line)) {
    if (line.empty()) continue;
    const Json j = Json::parse(line);
    const std::string k = j["k"].s;
    std::string err;
    std::string label = j.has("name") ? j["name"].s : k;
    // skipped by name: the port's own Guimard colours and pale panes there, meant (the TS has the darker ones)
    if (k == "landmark" && j["name"].s == "ediculeDauphine") { std::printf("SKIP landmark ediculeDauphine (port's Guimard colours)\n"); continue; }
    if (k == "prim") { MeshBuilder m; runPrim(j["name"].s, j["args"], m); err = cmpMesh(j["mesh"], m); verts += m.vertexCount(); }
    else if (k == "data") err = jsonDiff(j["result"], runData(j["name"].s, j["args"]), EPS, "result");
    else if (blankCount) { if (k == "landmark") { const int n0 = geo::blank_wall::COUNT; MeshBuilder m; build(j["name"].s, m, j["fit"]); if (const int n = geo::blank_wall::COUNT - n0) std::printf("BLANK %s %d %zu\n", j["name"].s.c_str(), n, m.vertexCount()); } }
    else if (k == "landmark") { g_curLandmark = j["name"].s; MeshBuilder m; build(j["name"].s, m, j["fit"]); err = cmpMesh(j["mesh"], m); verts += m.vertexCount(); }
    else if (k == "place") err = runPlace(j);
    cases++; tally[k].first++;
    if (!err.empty()) { failed++; tally[k].second++; if (shown++ < FAIL_SHOW) std::printf("FAIL %s %s: %s\n", k.c_str(), label.c_str(), err.c_str()); }
  }
  for (auto& t : tally) std::printf("  %-9s %5d cases, %d failed\n", t.first.c_str(), t.second.first, t.second.second);
  std::printf("%d cases, %d failed (%zu mesh vertices compared)\n", cases, failed, verts);
  return failed ? 1 : 0;
}
