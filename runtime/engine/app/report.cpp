// app/report.cpp — the ride's closing report, line for line what main.gd prints (runtime/tools/smoke.sh and soak.sh read it)
#include <algorithm>
#include "sound.hpp"
#include "app.hpp"
#include "render.hpp"
using namespace godot;
namespace app {
/** printf over Variants: %d %.Nf %s */
void say(const char* f, std::initializer_list<Variant> a) {
  std::string o; auto it = a.begin();
  for (const char* p = f; *p; p++) {
    if (*p != '%') { o += *p; continue; }
    std::string sp = "%"; while (*++p && !std::isalpha((unsigned char)*p)) sp += *p; const Variant v = it != a.end() ? *it++ : Variant(); char b[512];
    if (*p == 'd') { std::snprintf(b, sizeof b, (sp + "lld").c_str(), (long long)v.num()); o += b; } else if (*p == 'f') { std::snprintf(b, sizeof b, (sp + "f").c_str(), v.num()); o += b; } else o += v.str().s;
  }
  std::puts(o.c_str()); std::fflush(stdout);
}
static double mon(Performance::Monitor m) { return Performance::get_singleton()->get_monitor(m); }
#define G(k) s.get(k, 0)
#define N(k) s.get(k, 0).num()
void sayMemt(const Dictionary& s) { say("RIDE-MEMT sim=%.0f fp_mb=%.0f heap_mb=%.0f tiles=%d data=%d unloaded=%d map_edges=%d city_edges_in=%d city_nodes=%d grade=%d lm_pending=%d frame_max=%.1f hold=%.1f dist=%.0f trims=%d trim_max_ms=%.1f", {G("sim_s"), G("footprint_mb"), G("heap_mb"), G("tiles_loaded"), G("data_tiles"), G("tiles_unloaded"), G("map_edges"), G("city_edges_in"), G("city_nodes"), G("grade_ids"), G("lm_pending"), G("max_frame_ms"), G("hold_s"), G("dist_m"), G("trims"), G("max_trim_ms")}); }
void sayBuilt(const Dictionary& s) { say("CITYPORT tiles=%d buildings=%d failed=%d verts=%d tris=%d meshes=%d build_ms=%d ground_ms=%d ground_parts=%d landmarks=%d instances=%d", {G("tiles"), G("buildings"), G("failed"), G("vertices"), G("triangles"), G("meshes"), G("build_ms"), G("ground_ms"), G("ground_parts"), G("landmarks"), G("instances")}); }
void sayRide(const Dictionary& s, bool bad, double wall0, double gpu_sum, double gpu_max, double cpu_sum, double rn) {
  say("RIDE-SMOKE sim=%.0fs dist=%.0fm vmax=%.1fm/s tiles_loaded=%d built=%d unloaded=%d dropped=%d max_frame_ms=%.1f max_adopt_ms=%.1f tile_build_ms(avg/max)=%.0f/%.0f load_ms=%.0f hold_s=%.1f nan=%d stalls=%d still_max_s=%.0f dest=%d replans=%d arrivals=%d uturns=%d walls=%d cars=%d/%d people=%d/%d cyc=%d coll=%d sim_ms(avg/max)=%.1f/%.1f wall_s=%.0f %s", {G("sim_s"), G("dist_m"), G("max_speed"), G("tiles_loaded"), G("tiles_built"), G("tiles_unloaded"), G("tiles_dropped"), G("max_frame_ms"), G("max_adopt_ms"), G("avg_tile_build_ms"), G("max_tile_build_ms"), G("load_ms"), G("hold_s"), G("nan_frames"), G("stalls"), G("still_max_s"), G("destinations"), G("replans"), G("arrivals"), G("uturns"), G("walls"), G("cars"), G("max_cars"), N("walkers") + N("cyclists"), G("max_people"), G("cyclists"), G("collisions"), G("sim_avg_ms"), G("sim_max_ms"), now() - wall0, bad ? "FAIL" : "PASS"});
  say("RIDE-FREE on=%d spared=%d through_car=%d hits=%d falls=%d backs=%d walks=%d put_back=%d person_s=%.1f view=%d view_changes=%d cam_inside_s=%.2f", {G("free"), G("free_spared"), G("free_through"), G("free_hits"), G("free_falls"), G("free_backs"), G("free_walks"), G("free_put"), G("free_person_s"), G("cam_view"), G("cam_changes"), G("cam_inside_s")});   // free rider
  say("RIDE-MEM footprint_mb=%.0f", {G("footprint_mb")});
  say("RIDE-STREAM data_tiles=%d ride_tiles=%d ride_in=%d ride_forgot=%d data_forgot=%d rebuilds=%d max_ride_evt_ms=%.1f map_edges=%d map_slots=%d map_pruned=%d edges_in=%d grade_ids=%d city_edges_in=%d city_nodes=%d lm_resolved=%d lm_pending=%d lm_byid=%d hold_by=%s unbuilt_under_s=%.1f unbuilt_ahead_s=%.1f", {G("data_tiles"), G("ride_tiles"), G("ride_in"), G("ride_forgot"), G("data_forgot"), G("rebuilds"), G("max_ride_evt_ms"), G("map_edges"), G("map_slots"), G("map_pruned"), G("edges_in"), G("grade_ids"), G("city_edges_in"), G("city_nodes"), G("lm_resolved"), G("lm_pending"), G("lm_byid"), G("hold_by"), G("unbuilt_under_s"), G("unbuilt_ahead_s")});
  { constexpr size_t TRIS_TOP = 10; const Variant v = s.get("tris_by", Dictionary()); const Dictionary* d = v.as<Dictionary>(Variant::DICTIONARY); auto t = d ? d->items() : Dictionary().items(); std::stable_sort(t.begin(), t.end(), [](const auto& a, const auto& b) { return a.second.num() > b.second.num(); }); std::string l;
    for (size_t i = 0; i < std::min(TRIS_TOP, t.size()); i++) l += " " + t[i].first.s + "=" + std::to_string((long long)t[i].second.num()); say("RIDE-TRIS%s", {String(l.c_str())}); }
  say("RIDE-TEXMEM texture_mem_MB=%.1f buffer_mem_MB=%.1f video_mem_MB=%.1f", {mon(Performance::RENDER_TEXTURE_MEM_USED) / 1048576.0, mon(Performance::RENDER_BUFFER_MEM_USED) / 1048576.0, mon(Performance::RENDER_VIDEO_MEM_USED) / 1048576.0});
  say("RIDE-TEX files=%d cache_hits=%d encoded=%d raw_loaded_MB=%.1f packed_loaded_MB=%.1f encode_ms=%d load_ms=%d", {G("tex_files"), G("tex_hits"), G("tex_encoded"), N("tex_raw_bytes") / 1048576.0, N("tex_packed_bytes") / 1048576.0, G("tex_encode_ms"), G("tex_load_ms")});
  say("RIDE-GPU render_gpu_ms avg/max=%.2f/%.2f render_cpu_ms avg=%.2f (frames after 20 s: %d)", {gpu_sum / std::max(1.0, rn), gpu_max, cpu_sum / std::max(1.0, rn), rn});
  say("RIDE-LOD meshes=%d tris0=%d tris_coarsest=%d worker_ms=%d fps_avg=%.1f frames=%d", {G("lod_meshes"), G("lod_tris0"), G("lod_tris_last"), G("lod_ms"), N("frames") / std::max(0.1, now() - wall0 - N("load_ms") / 1000.0), G("frames")});
  say("RIDE-VEG trees=%d palms=%d plants=%d tile_inst=%d groups=%d glbs=%d glb_MB=%.1f tex=%d tex_MB=%.1f veg_ms(sum/max_tile)=%d/%d gen=%d gen_ms=%d glb_skipped_MB=%.1f", {G("veg_trees"), G("veg_palms"), G("veg_plants"), G("veg_inst"), G("veg_groups"), G("veg_glbs"), N("veg_glb_bytes") / 1048576.0, G("veg_texs"), N("veg_tex_bytes") / 1048576.0, G("veg_ms"), G("veg_max_ms"), G("veg_gens"), G("veg_gen_ms"), N("veg_gen_skipped_bytes") / 1048576.0});
  say("RIDE-CAPS car_near_max=%d car_wheels_max=%d car_cap_hits=%d shapes=%d crowd_max=%d crowd_built=%d parked_now=%d parked_total=%d parked_sim=%d", {G("car_near_max"), G("car_wheels_max"), G("car_cap_hits"), G("car_shapes"), G("crowd_max"), G("crowd_built"), G("parked_now"), G("parked_total"), G("parked_sim")});
  say("RIDE-TERRACES terraces=%d seats=%d diners_placed=%d diners_drawn=%d diner_bodies=%d", {G("terraces_built"), G("terrace_seats"), G("diners_placed"), G("diners_drawn"), G("diner_bodies")});
  say("RIDE-RIDERS riders_max=%d riders_now=%d rider_bodies=%d fitted=%d two_wheelers_max=%d", {G("riders_max"), G("riders_drawn"), G("rider_bodies"), G("riders_fitted"), G("two_max")});
  say("RIDE-BUMPS bumps=%d dog_bumps=%d lead_bumps=%d car_bumps=%d collisions=%d tumble_s=%.1f", {G("bumps"), G("dog_bumps"), G("lead_bumps"), G("car_bumps"), G("collisions"), G("tumble_s")});
  say("RIDE-HOUSES tiles=%d houses=%d tris=%d", {G("houses_tiles"), G("houses"), G("houses_tris")});
  if (sound::played()) say("RIDE-SOUND cues=%d loudest=%.2f", {(int64_t)sound::played(), sound::level()}); { const std::string q = sound::report(); std::printf("%s\n", q.c_str()); }
  say("RIDE-RULES cars=%d where_not_allowed=%d signal_lamps=%d", {G("cars_all"), G("cars_not_allowed"), G("signal_lamps")});
  say("RIDE-AFFICHES faces=%d", {G("affiche_faces")});
  say("RIDE-MOSAICS tiles=%d pieces=%d halls=%d squares=%d", {G("mosaic_tiles"), G("mosaic_pieces"), G("mosaic_halls"), G("mosaic_squares")});
  say("RIDE-IVY tiles=%d tris=%d", {G("ivy_tiles"), G("ivy_tris")});
  say("RIDE-FERRIS built=%d shown=%d tris=%d", {G("ferris_built"), G("ferris_shown"), G("ferris_tris")});
  say("RIDE-FLAGS n=%d poles_loaded=%d flags=%d streamers=%d", {G("flags_poles"), G("flags_loaded"), G("flags_flags"), G("flags_streamers")});
  say("RIDE-TRAMS rails=%d trains=%d cars_near_max=%d cap_hits=%d update_ms_max=%.2f", {G("tram_rails"), G("tram_trains"), G("tram_near_max"), G("tram_cap_hits"), G("tram_update_ms_max")});
  say("RIDE-BOATS moored=%d tiles=%d moving=%d paths=%d drawn_max=%d update_ms_max=%.2f adopt_ms_max=%.2f", {G("boats_moored"), G("boats_tiles"), G("boats_moving"), G("boats_paths"), G("boats_drawn_max"), G("boats_update_ms_max"), G("boats_adopt_ms_max")});
  say("RIDE-STATUES attached=%d placed=%d  procedural=%d (pedestals=%d monuments=%d of %d placed / %d entries) glb=%d (max %d, files %d max %d, loads %d, failed %d, tick_ms_max=%.1f) vases=%d shown=%d", {G("statues_attached"), G("statues_attached_placed"), N("statues_pedestals") + N("statues_monuments"), G("statues_pedestals"), G("statues_monuments"), G("statues_placed"), G("statues_entries"), G("statues_glb"), G("statues_glb_max"), G("statues_files"), G("statues_files_max"), G("statues_loads"), G("statues_failed"), G("statues_tick_ms_max"), G("vases"), G("vase_cells_shown")});
  say("RIDE-RENDER prims_in_frame=%d draws=%d", {(int64_t)eng::stats.prims, eng::stats.draws});
  if (eng::stats.gpuErrors) say("RIDE-GPUERR validation=%d", {eng::stats.gpuErrors});
  if (eng::stats.missingShaders) say("RIDE-SHADERS missing=%d", {eng::stats.missingShaders});
}
}  // namespace app
