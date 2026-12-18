extends CanvasLayer
# Minimal HUD (src/ui/hud.ts: the speedometer pill top-centre, the job line bottom-centre; delivery-card.ts one-liner). Fed by main.gd from RidePort.get_stats().
# Sizes follow the viewport height (HUD_SCALE) so a phone-sized window stays legible. GP_NOHUD=1 hides it.
const HUD_SCALE := 0.06      # font px per viewport px of height (400 px tall -> 24 px)
const MIN_FONT := 16
const PILL_ALPHA := 0.55     # --panel
var speed_l: Label
var unit_l: Label
var dist_l: Label
var watts_l: Label
var job_l: Label
var level_l: Label
# hud.ts banner(title, sub, ms): the bump's words (game.ts:4083 / :4144), centred a third down, for banner_ms after bump_seq changes
var banner_p: PanelContainer
var banner_t: Label
var banner_s: Label
var _bump_seq := 0
var _banner_until := 0
var imperial := false
var _last_job := ""
func _ready() -> void:
	layer = 10
	if OS.get_environment("GP_NOHUD") == "1": visible = false; return
	var fs := _fs()
	var top := _pill(Control.PRESET_CENTER_TOP, 6)
	var row := HBoxContainer.new(); row.add_theme_constant_override("separation", int(fs * 0.3)); top.add_child(row)
	speed_l = _label(row, "0", int(fs * 1.5), true)
	unit_l = _label(row, "km/h", int(fs * 0.55), false)
	dist_l = _label(row, "0.00 km", int(fs * 0.7), false)
	watts_l = _label(row, "", int(fs * 0.7), false)
	var bot := _pill(Control.PRESET_CENTER_BOTTOM, -6)
	job_l = _label(bot, "", int(fs * 0.7), false)
	var left := _pill(Control.PRESET_TOP_LEFT, 6)
	level_l = _label(left, "", int(fs * 0.55), false)
	banner_p = _pill(Control.PRESET_CENTER, 0)
	banner_p.offset_top -= get_viewport().get_visible_rect().size.y * 0.17
	banner_p.offset_bottom -= get_viewport().get_visible_rect().size.y * 0.17
	var col := VBoxContainer.new(); banner_p.add_child(col)
	banner_t = _label(col, "", int(fs * 1.1), true); banner_t.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	banner_s = _label(col, "", int(fs * 0.55), false); banner_s.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	banner_p.visible = false
func _fs() -> int:
	return maxi(MIN_FONT, int(get_viewport().get_visible_rect().size.y * HUD_SCALE))
func _pill(preset: int, dy: int) -> PanelContainer:
	var p := PanelContainer.new()
	var sb := StyleBoxFlat.new(); sb.bg_color = Color(0.08, 0.09, 0.12, PILL_ALPHA); sb.set_corner_radius_all(int(_fs() * 0.5))
	sb.content_margin_left = _fs() * 0.6; sb.content_margin_right = _fs() * 0.6; sb.content_margin_top = _fs() * 0.2; sb.content_margin_bottom = _fs() * 0.2
	p.add_theme_stylebox_override("panel", sb)
	add_child(p)
	p.set_anchors_and_offsets_preset(preset, Control.PRESET_MODE_MINSIZE, 8)
	p.grow_horizontal = Control.GROW_DIRECTION_END if preset == Control.PRESET_TOP_LEFT else Control.GROW_DIRECTION_BOTH
	if preset == Control.PRESET_CENTER_BOTTOM: p.grow_vertical = Control.GROW_DIRECTION_BEGIN
	p.visible = true
	return p
func _label(parent: Node, text: String, size: int, bold: bool) -> Label:
	var l := Label.new(); l.text = text
	l.add_theme_font_size_override("font_size", size)
	l.add_theme_color_override("font_color", Color(0.96, 0.96, 0.98))
	l.add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.8)); l.add_theme_constant_override("outline_size", 3)
	l.size_flags_vertical = Control.SIZE_SHRINK_END
	parent.add_child(l)
	return l
# hud.ts update(): speed (whole numbers, a standstill is zero), unit, distance, watts; the job line from delivery-card.ts
func refresh(s: Dictionary, watts: float) -> void:
	if speed_l == null: return
	imperial = s.get("region", "") == "sf"
	var v: float = s.speed * (2.23694 if imperial else 3.6)
	speed_l.text = "0" if s.speed < 0.3 else str(roundi(v))
	unit_l.text = "mph" if imperial else "km/h"
	dist_l.text = ("· %.2f mi" % (s.dist_m / 1609.344)) if imperial else ("· %.2f km" % (s.dist_m / 1000.0))
	watts_l.text = ("· %d W" % roundi(watts)) if watts > 0 else ""
	var line := ""
	# delivery-card.ts: an item-less job is a "Delivery"; "Pick up at" a named kitchen (job.source), else "Pick up near"
	var item: String = s.get("job_item", "")
	var what := item if item != "" else "Delivery"
	match int(s.get("job_phase", 0)):
		1: line = "New order: %s  -> %s" % [what, s.get("job_to", "")]
		2:
			line = ("Pick up at %s" if str(s.get("job_source", "")) != "" else "Pick up near %s") % s.get("job_from", "")
			if item != "": line += "  (%s)" % item
		3: line = "%s -> deliver near %s" % [what, s.get("job_to", "")]
	job_l.get_parent().visible = line != ""
	if line != _last_job: job_l.text = line; _last_job = line
	var seq: int = s.get("bump_seq", 0)
	if seq != _bump_seq:
		_bump_seq = seq; banner_t.text = s.get("bump_title", ""); banner_s.text = s.get("bump_sub", "")
		_banner_until = Time.get_ticks_msec() + int(s.get("banner_ms", 2600.0)); banner_p.visible = true
	elif banner_p.visible and Time.get_ticks_msec() > _banner_until: banner_p.visible = false
	level_l.text = "Lv %d  ·  %d delivered" % [s.get("level", 1), s.get("deliveries", 0)]
