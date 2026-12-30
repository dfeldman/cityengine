extends Node3D
# Command line (after --):  --smoke  build, print one line, quit   --shot=<png>  build, save a screenshot, quit
#   --city= --tx= --tz= --radius= --repo=   override the CityPort properties   --simple  the placeholder facade shader (fallback)
#   --ride-smoke=<sim seconds>  hands-off ride headless, print one RIDE line, exit 1 on a stall / NaN   --ride-shot[=<dir>]  ride, save ride-{10,40,80}.png (640x400) at those sim seconds
#   --ride-city= --view=<ring> --power=<W> --seed=<n>
#   --pack-sweep  (ASSETS.md Inventory) the ride's streaming focus visits every tile of --city, so GP_FILELOG=1 logs every file a
#     tile build, adoption or start reads at this --quality; prints SWEEP lines, exit 1 when a tile was never built
#   --cam=x,y,z,tx,ty,tz  camera and target in Godot world coordinates (z negated vs the TS)   --fov=<deg>
@onready var port: CityPort = $CityPort
var shot := ""
var smoke := false
var frames_after := 0
var cam_arg := ""
var fov := 0.0
@onready var ride: RidePort = $RidePort
@onready var sky: SkyPort = $SkyPort
@onready var hud = $Hud
var ride_smoke := 0.0
var ride_shot := ""
var ride_mode := false
var shot_times := [10.0, 40.0, 80.0]
var shot_i := 0
var settle := -1
var ride_city := ""
var ride_view := -1
var ride_power := -1.0
var ride_seed := 1
var ride_lod := -1
var ride_lod_thresh := -1.0
var uncap := false
var gpu_sum := 0.0
var gpu_max := 0.0
var cpu_sum := 0.0
var rn := 0
var ride_traffic := -1
var ride_crowd := -1
var wall0 := 0.0
var pack_sweep := false  # --pack-sweep
var rec_after_ready := -1  # --rec-after-ready=FRAMES (runtime/tools/record.sh): print RIDE-READY frame=N once the start ring is drawn, quit FRAMES later
var rec_ready_frame := -1
var rec_idle := 0
const REC_IDLE_FRAMES := 15  # streaming_idle() frames in a row before the clip counts as loaded (textures/first adoptions settle)
var sw_stops: Array = []      # focus tiles, each Vector2i
var sw_i := -1
var sw_idle := 0
var sw_t0 := 0.0
var sw_built := {}            # "tx_tz" -> true: every tile root adopted so far
var sw_want := {}             # every tile of the city
var sw_retried := false
var packs := ""          # --packs=a.zip:b.zip (ASSETS.md): mounted in order, the last on top
var packs_only := false
var pack_index := "http://127.0.0.1:8765/index.json"  # --pack-index=URL (the R2 index once published)
var download_ids: Array = []                          # --download=paris-basic,sf-basic: fetch these (and what they require), then quit  # --packs-only: no loose repo files, only mounted packs

func _ready() -> void:
	# iOS passes no command line: GP_ARGS (simctl launch: SIMCTL_CHILD_GP_ARGS) carries the same flags; on a phone with
	# none at all, the hands-off ride starts
	var args := Array(OS.get_cmdline_user_args())
	var env_args := OS.get_environment("GP_ARGS")
	if env_args != "": args.append_array(Array(env_args.split(" ", false)))
	if args.is_empty() and OS.has_feature("ios"): ride_mode = true
	for a in args:
		if a == "--smoke": smoke = true
		elif a.begins_with("--shot="): shot = a.substr(7)
		elif a.begins_with("--city="): port.city = a.substr(7)
		elif a.begins_with("--repo="): port.repo_root = a.substr(7)
		elif a.begins_with("--tx="): port.tx = int(a.substr(5))
		elif a.begins_with("--tz="): port.tz = int(a.substr(5))
		elif a.begins_with("--radius="): port.radius = int(a.substr(9))
		elif a == "--simple": port.simple_shader = true
		elif a == "--no-landmarks": port.landmarks = false
		elif a.begins_with("--ride-smoke="): ride_smoke = float(a.substr(13)); ride_mode = true
		elif a.begins_with("--shot-times="):
			shot_times = []
			for t in a.substr(13).split(","): shot_times.append(float(t))
		elif a.begins_with("--ride-shot"):
			ride_shot = a.substr(12) if a.begins_with("--ride-shot=") else ProjectSettings.globalize_path("res://"); ride_mode = true
		elif a.begins_with("--ride-city="): ride_city = a.substr(12)
		elif a == "--ride": ride_mode = true  # plain hands-off ride (e.g. with Godot's --write-movie for test recordings)
		elif a.begins_with("--rec-after-ready="): rec_after_ready = int(a.substr(18)); ride_mode = true
		elif a.begins_with("--view="): ride_view = int(a.substr(7))
		elif a.begins_with("--power="): ride_power = float(a.substr(8))
		elif a.begins_with("--seed="): ride_seed = int(a.substr(7))
		elif a == "--no-lod": ride_lod = 0
		elif a.begins_with("--lod="): ride_lod = 1; ride_lod_thresh = float(a.substr(6))
		elif a == "--uncap": uncap = true
		elif a.begins_with("--traffic="): ride_traffic = int(a.substr(10))
		elif a.begins_with("--crowd="): ride_crowd = int(a.substr(8))
		elif a.begins_with("--cam="): cam_arg = a.substr(6)
		elif a.begins_with("--fov="): fov = float(a.substr(6))
		elif a.begins_with("--packs="): packs = a.substr(8)
		elif a == "--packs-only": packs_only = true
		elif a == "--pack-sweep": pack_sweep = true; ride_mode = true
		elif a.begins_with("--pack-index="): pack_index = a.substr(13)
		elif a.begins_with("--download="): download_ids = Array(a.substr(11).split(",", false))
	if not download_ids.is_empty():  # (ASSETS.md) fetch the packs, then quit: 0 when they are installed and verified
		var dl: Node = load("res://packs.gd").new()
		add_child(dl)
		dl.finished.connect(func(ok: bool, msg: String) -> void:
			print("PACKS ", "OK " if ok else "FAILED ", msg, " installed=", dl.installed())
			get_tree().quit(0 if ok else 1))
		dl.download(pack_index, download_ids)
		return
	_mount_packs()
	if ride_mode:
		_start_ride()
		return
	sky.city = port.city
	sky.build()
	hud.visible = false
	port.built.connect(_on_built)
	port.build()
func _start_ride() -> void:
	$Camera.set_process(false)
	$Camera.set_process_unhandled_input(false)
	ride.repo_root = port.repo_root
	if port.city != "cite-mini": ride.city = port.city
	if ride_city != "": ride.city = ride_city
	if ride_view >= 0: ride.view_ring = ride_view
	if ride_power > 0: ride.power = ride_power
	ride.seed = ride_seed
	ride.simple_ground = port.simple_shader
	ride.fixed_dt = 0.05
	Engine.max_fps = 0 if uncap else 60
	if uncap: DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	if ride_lod >= 0: ride.lod = ride_lod == 1
	if ride_lod_thresh > 0: ride.lod_threshold = ride_lod_thresh
	if ride_traffic >= 0: ride.traffic_level = ride_traffic
	if ride_crowd >= 0: ride.crowd_level = ride_crowd
	sky.city = ride.city
	sky.build()
	wall0 = Time.get_ticks_msec() / 1000.0
	RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), true)
	ride.start()
var mem_next := 60.0
func _ride_process() -> void:
	if ride.has_failed():   # an unknown city or unreadable data: fail fast, never hang a test or a kiosk
		get_tree().quit(1); return
	if not ride.is_ready(): return
	if pack_sweep:
		_sweep_step(); return
	if rec_after_ready >= 0:  # record.sh: the clip starts at the first frame the ride is fully loaded (Movie Maker frames = frames drawn)
		if rec_ready_frame < 0:
			rec_idle = rec_idle + 1 if ride.streaming_idle() else 0
			if rec_idle >= REC_IDLE_FRAMES:
				rec_ready_frame = Engine.get_frames_drawn(); print("RIDE-READY frame=%d" % rec_ready_frame)
		elif Engine.get_frames_drawn() - rec_ready_frame >= rec_after_ready:
			get_tree().quit(); return
	var s: Dictionary = ride.get_stats()
	hud.refresh(s, ride.power)
	if s.get("sim_s", 0.0) > 20.0:
		var vr := get_viewport().get_viewport_rid()
		var g := RenderingServer.viewport_get_measured_render_time_gpu(vr)
		gpu_sum += g; gpu_max = maxf(gpu_max, g); cpu_sum += RenderingServer.viewport_get_measured_render_time_cpu(vr); rn += 1
	if s.get("error", "") != "":
		printerr("RIDE error: ", s.error); get_tree().quit(1); return
	if ride_smoke > 0.0:
		if s.sim_s >= mem_next:  # one sample a sim minute (the soak's plateau check)
			mem_next += 60.0
			print("RIDE-MEMT sim=%.0f fp_mb=%.0f heap_mb=%.0f tiles=%d data=%d unloaded=%d map_edges=%d city_edges_in=%d city_nodes=%d grade=%d lm_pending=%d frame_max=%.1f hold=%.1f dist=%.0f trims=%d trim_max_ms=%.1f" % [s.sim_s, s.footprint_mb, s.get("heap_mb", 0.0), s.tiles_loaded, s.get("data_tiles", 0), s.tiles_unloaded, s.get("map_edges", 0), s.get("city_edges_in", 0), s.get("city_nodes", 0), s.get("grade_ids", 0), s.get("lm_pending", 0), s.max_frame_ms, s.hold_s, s.dist_m, s.get("trims", 0), s.get("max_trim_ms", 0.0)])
			if s.has("dbg"): print("RIDE-SIZES sim=%.0f %s" % [s.sim_s, s.dbg])
		if s.sim_s >= ride_smoke:
			var bad: bool = s.nan_frames > 0 or s.stalls > 0 or s.dist_m < 10.0
			print("RIDE-SMOKE sim=%.0fs dist=%.0fm vmax=%.1fm/s tiles_loaded=%d built=%d unloaded=%d dropped=%d max_frame_ms=%.1f max_adopt_ms=%.1f tile_build_ms(avg/max)=%.0f/%.0f load_ms=%.0f hold_s=%.1f nan=%d stalls=%d still_max_s=%.0f dest=%d replans=%d arrivals=%d uturns=%d walls=%d cars=%d/%d people=%d/%d cyc=%d coll=%d sim_ms(avg/max)=%.1f/%.1f wall_s=%.0f %s" % [
				s.sim_s, s.dist_m, s.max_speed, s.tiles_loaded, s.tiles_built, s.tiles_unloaded, s.tiles_dropped, s.max_frame_ms, s.max_adopt_ms, s.avg_tile_build_ms, s.max_tile_build_ms, s.load_ms, s.hold_s,
				s.nan_frames, s.stalls, s.still_max_s, s.destinations, s.replans, s.arrivals, s.uturns, s.walls, s.cars, s.max_cars, s.walkers + s.cyclists, s.max_people, s.cyclists, s.collisions, s.sim_avg_ms, s.sim_max_ms, Time.get_ticks_msec() / 1000.0 - wall0, "FAIL" if bad else "PASS"])
			print("RIDE-MEM footprint_mb=%.0f" % s.footprint_mb)
			print("RIDE-STREAM data_tiles=%d ride_tiles=%d ride_in=%d ride_forgot=%d data_forgot=%d rebuilds=%d max_ride_evt_ms=%.1f map_edges=%d map_slots=%d map_pruned=%d edges_in=%d grade_ids=%d city_edges_in=%d city_nodes=%d lm_resolved=%d lm_pending=%d lm_byid=%d hold_by=%s unbuilt_under_s=%.1f unbuilt_ahead_s=%.1f" % [
				s.get("data_tiles", 0), s.get("ride_tiles", 0), s.get("ride_in", 0), s.get("ride_forgot", 0), s.get("data_forgot", 0), s.get("rebuilds", 0), s.get("max_ride_evt_ms", 0.0), s.get("map_edges", 0), s.get("map_slots", 0), s.get("map_pruned", 0),
				s.get("edges_in", 0), s.get("grade_ids", 0), s.get("city_edges_in", 0), s.get("city_nodes", 0), s.get("lm_resolved", 0), s.get("lm_pending", 0), s.get("lm_byid", 0), s.get("hold_by", ""), s.get("unbuilt_under_s", 0.0), s.get("unbuilt_ahead_s", 0.0)])
			var tb: Dictionary = s.tris_by
			var keys := tb.keys(); keys.sort_custom(func(a, b): return tb[a] > tb[b])
			var tl := ""
			for k in keys.slice(0, 10): tl += " %s=%d" % [k, tb[k]]
			print("RIDE-TRIS", tl)
			var ri := RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME)
			print("RIDE-TEXMEM texture_mem_MB=%.1f buffer_mem_MB=%.1f video_mem_MB=%.1f" % [Performance.get_monitor(Performance.RENDER_TEXTURE_MEM_USED) / 1048576.0, Performance.get_monitor(Performance.RENDER_BUFFER_MEM_USED) / 1048576.0, Performance.get_monitor(Performance.RENDER_VIDEO_MEM_USED) / 1048576.0])
			print("RIDE-TEX files=%d cache_hits=%d encoded=%d raw_loaded_MB=%.1f packed_loaded_MB=%.1f encode_ms=%d load_ms=%d" % [s.tex_files, s.tex_hits, s.tex_encoded, s.tex_raw_bytes / 1048576.0, s.tex_packed_bytes / 1048576.0, s.tex_encode_ms, s.tex_load_ms])
			print("RIDE-GPU render_gpu_ms avg/max=%.2f/%.2f render_cpu_ms avg=%.2f (frames after 20 s: %d)" % [gpu_sum / maxf(1, rn), gpu_max, cpu_sum / maxf(1, rn), rn])
			print("RIDE-LOD meshes=%d tris0=%d tris_coarsest=%d worker_ms=%d fps_avg=%.1f frames=%d" % [s.lod_meshes, s.lod_tris0, s.lod_tris_last, s.lod_ms, s.frames / maxf(0.1, Time.get_ticks_msec() / 1000.0 - wall0 - s.load_ms / 1000.0), s.frames])
			print("RIDE-VEG trees=%d palms=%d plants=%d tile_inst=%d groups=%d glbs=%d glb_MB=%.1f tex=%d tex_MB=%.1f veg_ms(sum/max_tile)=%d/%d gen=%d gen_ms=%d glb_skipped_MB=%.1f" % [s.veg_trees, s.veg_palms, s.veg_plants, s.veg_inst, s.veg_groups, s.veg_glbs, s.veg_glb_bytes / 1048576.0, s.veg_texs, s.veg_tex_bytes / 1048576.0, s.veg_ms, s.veg_max_ms, s.veg_gens, s.veg_gen_ms, s.veg_gen_skipped_bytes / 1048576.0])
			print("RIDE-CAPS car_near_max=%d car_wheels_max=%d car_cap_hits=%d shapes=%d crowd_max=%d crowd_built=%d parked_now=%d parked_total=%d parked_sim=%d" % [s.car_near_max, s.car_wheels_max, s.car_cap_hits, s.car_shapes, s.crowd_max, s.crowd_built, s.parked_now, s.parked_total, s.parked_sim])
			print("RIDE-TERRACES terraces=%d seats=%d diners_placed=%d diners_drawn=%d diner_bodies=%d" % [s.get("terraces_built", 0), s.get("terrace_seats", 0), s.get("diners_placed", 0), s.get("diners_drawn", 0), s.get("diner_bodies", 0)])
			print("RIDE-RIDERS riders_max=%d riders_now=%d rider_bodies=%d fitted=%d two_wheelers_max=%d" % [s.get("riders_max", 0), s.get("riders_drawn", 0), s.get("rider_bodies", 0), s.get("riders_fitted", 0), s.get("two_max", 0)])
			print("RIDE-BUMPS bumps=%d dog_bumps=%d lead_bumps=%d car_bumps=%d collisions=%d tumble_s=%.1f" % [s.get("bumps", 0), s.get("dog_bumps", 0), s.get("lead_bumps", 0), s.get("car_bumps", 0), s.get("collisions", 0), s.get("tumble_s", 0.0)])
			print("RIDE-HOUSES tiles=%d houses=%d tris=%d" % [s.get("houses_tiles", 0), s.get("houses", 0), s.get("houses_tris", 0)])
			print("RIDE-MOSAICS tiles=%d pieces=%d halls=%d squares=%d" % [s.get("mosaic_tiles", 0), s.get("mosaic_pieces", 0), s.get("mosaic_halls", 0), s.get("mosaic_squares", 0)])
			print("RIDE-IVY tiles=%d tris=%d" % [s.get("ivy_tiles", 0), s.get("ivy_tris", 0)])
			print("RIDE-FERRIS built=%d shown=%d tris=%d" % [s.get("ferris_built", 0), s.get("ferris_shown", 0), s.get("ferris_tris", 0)])
			print("RIDE-FLAGS n=%d poles_loaded=%d flags=%d streamers=%d" % [s.get("flags_poles", 0), s.get("flags_loaded", 0), s.get("flags_flags", 0), s.get("flags_streamers", 0)])
			print("RIDE-TRAMS rails=%d trains=%d cars_near_max=%d cap_hits=%d update_ms_max=%.2f" % [s.tram_rails, s.tram_trains, s.tram_near_max, s.tram_cap_hits, s.tram_update_ms_max])
			print("RIDE-BOATS moored=%d tiles=%d moving=%d paths=%d drawn_max=%d update_ms_max=%.2f adopt_ms_max=%.2f" % [s.get("boats_moored", 0), s.get("boats_tiles", 0), s.get("boats_moving", 0), s.get("boats_paths", 0), s.get("boats_drawn_max", 0), s.get("boats_update_ms_max", 0.0), s.get("boats_adopt_ms_max", 0.0)])
			print("RIDE-STATUES attached=%d placed=%d  procedural=%d (pedestals=%d monuments=%d of %d placed / %d entries) glb=%d (max %d, files %d max %d, loads %d, failed %d, tick_ms_max=%.1f) vases=%d shown=%d" % [s.get("statues_attached", 0), s.get("statues_attached_placed", 0), s.get("statues_pedestals", 0) + s.get("statues_monuments", 0), s.get("statues_pedestals", 0), s.get("statues_monuments", 0), s.get("statues_placed", 0), s.get("statues_entries", 0), s.get("statues_glb", 0), s.get("statues_glb_max", 0), s.get("statues_files", 0), s.get("statues_files_max", 0), s.get("statues_loads", 0), s.get("statues_failed", 0), s.get("statues_tick_ms_max", 0.0), s.get("vases", 0), s.get("vase_cells_shown", 0)])
			print("RIDE-RENDER prims_in_frame=", ri, " draws=", RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME))
			get_tree().quit(1 if bad else 0)
	elif ride_shot != "":
		if shot_i >= shot_times.size(): get_tree().quit(); return
		if settle < 0 and s.sim_s >= shot_times[shot_i]:
			ride.paused = true; settle = 0
		elif settle >= 0 and ride.streaming_idle():
			settle += 1
			if settle == 10:
				var f := "%s/ride-%d.png" % [ride_shot, int(shot_times[shot_i])]
				get_viewport().get_texture().get_image().save_png(f)
				var cp := get_viewport().get_camera_3d().global_position; print("RIDE-CAM ts=%.2f,%.2f,%.2f" % [cp.x, cp.y, -cp.z]); print("RIDE shot ", f, " sim=%.1f dist=%.0f tiles=%d speed=%.1f trams_near=%d" % [s.sim_s, s.dist_m, s.tiles_loaded, s.speed, s.tram_now])
				shot_i += 1; settle = -1; ride.paused = false
		elif settle >= 0:
			settle = 0
func _on_built() -> void:
	var s: Dictionary = port.get_stats()
	print("CITYPORT tiles=%d buildings=%d failed=%d verts=%d tris=%d meshes=%d build_ms=%d ground_ms=%d ground_parts=%d landmarks=%d instances=%d" % [s.tiles, s.buildings, s.failed, s.vertices, s.triangles, s.meshes, s.build_ms, s.get("ground_ms", 0), s.get("ground_parts", 0), s.get("landmarks", 0), s.get("instances", 0)])
	print("CITYPORT-VEG trees=%d palms=%d plants=%d tile_inst=%d groups=%d glbs=%d glb_MB=%.1f tex_MB=%.1f" % [s.veg_trees, s.veg_palms, s.veg_plants, s.veg_inst, s.veg_groups, s.veg_glbs, s.veg_glb_bytes / 1048576.0, s.veg_tex_bytes / 1048576.0])
	# aim the camera at the centre of the built area
	var cam: Camera3D = $Camera
	print("CITYPORT centre ", port.get_centre())
	var c: Vector3 = port.get_centre()
	cam.position = c + Vector3(0, 180, 220)
	cam.look_at(c, Vector3.UP)
	if fov > 0.0: cam.fov = fov
	if cam_arg != "":
		var v := cam_arg.split_floats(",")
		cam.position = Vector3(v[0], v[1], v[2])
		cam.look_at(Vector3(v[3], v[4], v[5]), Vector3.UP)
	cam.set("yaw", cam.rotation.y)
	cam.set("pitch", cam.rotation.x)
	if smoke and shot == "": get_tree().quit()
	elif shot != "":
		RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), true)
		frames_after = 1
func _process(_dt: float) -> void:
	if ride_mode:
		_ride_process()
		return
	if frames_after > 0:
		frames_after += 1
		if frames_after == 8:
			var vr := get_viewport().get_viewport_rid()
			print("CITYPORT-RENDER draws=%d prims=%d gpu_ms=%.2f cpu_ms=%.2f" % [RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME), RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME), RenderingServer.viewport_get_measured_render_time_gpu(vr), RenderingServer.viewport_get_measured_render_time_cpu(vr)])
			get_viewport().get_texture().get_image().save_png(shot)
			print("CITYPORT shot ", shot)
			get_tree().quit()

# Data packs (runtime/ASSETS.md). The game builds paths as repo_root + "/public/..."; pack entries are those paths made
# relative to the root. On a phone the root is virtual and every pack in user://packs is mounted (shared first, then
# each city's basic, then its advanced: a pack's `requires` come before it).
func _mount_packs() -> void:
	var phone := OS.has_feature("mobile")
	if phone and not OS.get_cmdline_user_args().has("--repo") and port.repo_root.begins_with("/Users/"):
		port.repo_root = "/packroot"
	DataPacks.set_root(port.repo_root)
	var list: Array = []
	if packs != "":
		list = Array(packs.split(":", false))
	elif phone:
		var dir := ProjectSettings.globalize_path("user://packs")
		for f in DirAccess.get_files_at(dir):
			if f.ends_with(".zip"): list.append(dir + "/" + f)
		list.sort_custom(func(x, y): return _pack_rank(x) < _pack_rank(y))
	for z in list:
		var id := DataPacks.mount(z)
		print("PACK mounted ", id if id != "" else "(failed) " + z)
	if packs_only or phone:
		DataPacks.set_disk_fallback(false)

func _pack_rank(zip: String) -> int:
	var m: Variant = JSON.parse_string(DataPacks.manifest_of(zip))
	var kind: String = m.get("kind", "") if m is Dictionary else ""
	return 0 if kind == "shared" else 1 if kind == "basic" else 2

# --pack-sweep (ASSETS.md Inventory): the ride's own tile pipeline over the whole city. Stops on a grid with the stride of
# the built ring (2 view_ring + 1, so the rings tile the plane), in serpentine order; at each stop wait until streaming has
# been idle SWEEP_IDLE_FRAMES frames (the wanted ring is recomputed on the frame after the move), then record the adopted
# tile roots (children named tx_tz). The ride itself keeps going (its cars, crowd and rider read what they read).
const SWEEP_IDLE_FRAMES := 10
const SWEEP_STOP_MAX_S := 300.0
func _sweep_step() -> void:
	if sw_i < 0:
		var flat: PackedInt32Array = DataPacks.city_tiles(ride.city)
		var x0 := 1 << 30; var x1 := -(1 << 30); var z0 := 1 << 30; var z1 := -(1 << 30)
		for i in range(0, flat.size(), 2):
			sw_want["%d_%d" % [flat[i], flat[i + 1]]] = true
			x0 = mini(x0, flat[i]); x1 = maxi(x1, flat[i]); z0 = mini(z0, flat[i + 1]); z1 = maxi(z1, flat[i + 1])
		var r: int = ride.view_ring
		var st := 2 * r + 1
		var row := 0
		for z in range(z0 + r, z1 + r + 1, st):
			var xs := range(x0 + r, x1 + r + 1, st)
			if row % 2 == 1: xs.reverse()
			row += 1
			for x in xs:
				var any := false
				for dz in range(-r, r + 1):
					for dx in range(-r, r + 1):
						if sw_want.has("%d_%d" % [x + dx, z + dz]): any = true
				if any: sw_stops.append(Vector2i(x, z))
		print("SWEEP city=%s tiles=%d view_ring=%d stops=%d" % [ride.city, sw_want.size(), r, sw_stops.size()])
		sw_i = 0; sw_idle = 0; sw_t0 = Time.get_ticks_msec() / 1000.0
		DataPacks.sweep_focus(sw_stops[0].x, sw_stops[0].y)
		return
	if ride.streaming_idle(): sw_idle += 1
	else: sw_idle = 0
	var now := Time.get_ticks_msec() / 1000.0
	if sw_idle < SWEEP_IDLE_FRAMES and now - sw_t0 < SWEEP_STOP_MAX_S: return
	if sw_idle < SWEEP_IDLE_FRAMES: printerr("SWEEP stop %d timed out" % sw_i)
	for c in ride.get_children():
		var n := String(c.name)
		if sw_want.has(n): sw_built[n] = true
	print("SWEEP stop %d/%d built=%d/%d wall_s=%.0f fp_mb=%.0f" % [sw_i + 1, sw_stops.size(), sw_built.size(), sw_want.size(), now - wall0, ride.get_stats().get("footprint_mb", 0.0)])
	sw_i += 1
	if sw_i < sw_stops.size():
		DataPacks.sweep_focus(sw_stops[sw_i].x, sw_stops[sw_i].y); sw_idle = 0; sw_t0 = now
		return
	var unbuilt: Array = []
	for k in sw_want:
		if not sw_built.has(k): unbuilt.append(k)
	if not unbuilt.is_empty() and not sw_retried:  # (a tile can be adopted and dropped between two looks): one more stop on each
		sw_retried = true
		print("SWEEP retry %d tiles: %s" % [unbuilt.size(), ",".join(unbuilt.slice(0, 20))])
		for k in unbuilt:
			var p: PackedStringArray = k.split("_")
			sw_stops.append(Vector2i(int(p[0]), int(p[1])))
		DataPacks.sweep_focus(sw_stops[sw_i].x, sw_stops[sw_i].y); sw_idle = 0; sw_t0 = now
		return
	DataPacks.sweep_off()
	print("SWEEP done city=%s tiles=%d built=%d unbuilt=%d wall_s=%.0f %s %s" % [ride.city, sw_want.size(), sw_built.size(), unbuilt.size(), now - wall0, "PASS" if unbuilt.is_empty() else "FAIL", ",".join(unbuilt.slice(0, 20))])
	get_tree().quit(0 if unbuilt.is_empty() else 1)
