extends Node
## Data-pack downloader (runtime/ASSETS.md): index.json -> the chosen packs and everything they require ->
## user://packs/<id>.zip.part -> size and sha256 checked -> renamed to <id>.zip. A verified pack replaces the old one
## only after the new one checks out. Emits `finished(ok, message)`.

signal finished(ok: bool, message: String)
signal progress(id: String, done_bytes: int, total_bytes: int)

const DIR := "user://packs"

var index_url := ""
var _http: HTTPRequest
var _queue: Array = []        # pack entries from the index, in download order
var _current: Dictionary = {}

func _ready() -> void:
	_http = HTTPRequest.new()
	_http.use_threads = true
	add_child(_http)
	_http.request_completed.connect(_on_done)

## The packs installed now: id -> version (from each zip's manifest).
static func installed() -> Dictionary:
	var out := {}
	var dir := ProjectSettings.globalize_path(DIR)
	if not DirAccess.dir_exists_absolute(dir): return out
	for f in DirAccess.get_files_at(dir):
		if not f.ends_with(".zip"): continue
		var m: Variant = JSON.parse_string(DataPacks.manifest_of(dir + "/" + f))
		if m is Dictionary: out[m.get("id", f.get_basename())] = m.get("version", "")
	return out

## Fetch the index, then download `ids` and their `requires`, skipping packs already at the index's version.
func download(url: String, ids: Array) -> void:
	index_url = url
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(DIR))
	_current = {"stage": "index", "ids": ids}
	_http.download_file = ""
	var err := _http.request(url)
	if err != OK: finished.emit(false, "index request failed: %d" % err)

func _on_done(result: int, code: int, _headers: PackedStringArray, body: PackedByteArray) -> void:
	if _current.get("stage") == "index":
		if result != HTTPRequest.RESULT_SUCCESS or code != 200:
			finished.emit(false, "index: result %d, HTTP %d" % [result, code]); return
		var idx: Variant = JSON.parse_string(body.get_string_from_utf8())
		if not (idx is Dictionary) or int(idx.get("format", 0)) != 1:
			finished.emit(false, "index: unknown format"); return
		var by_id := {}
		for p in idx.get("packs", []): by_id[p["id"]] = p
		var have := installed()
		var order: Array = []
		for id in _current["ids"]:
			if not _add_with_requires(id, by_id, order, 0):
				finished.emit(false, "index has no pack " + str(id)); return
		_queue = order.filter(func(p): return have.get(p["id"], "") != p["version"])
		_next(); return
	# a pack finished downloading into .part
	var p: Dictionary = _current["pack"]
	var part: String = ProjectSettings.globalize_path(DIR + "/" + p["id"] + ".zip.part")
	if result != HTTPRequest.RESULT_SUCCESS or code != 200:
		DirAccess.remove_absolute(part)
		finished.emit(false, "%s: result %d, HTTP %d" % [p["id"], result, code]); return
	var size := _file_size(part)
	if size != int(p["bytes"]):
		DirAccess.remove_absolute(part)
		finished.emit(false, "%s: %d bytes, the index says %d" % [p["id"], size, int(p["bytes"])]); return
	if FileAccess.get_sha256(part) != str(p["sha256"]):
		DirAccess.remove_absolute(part)
		finished.emit(false, p["id"] + ": sha256 differs from the index"); return
	var final := part.trim_suffix(".part")
	if FileAccess.file_exists(final): DirAccess.remove_absolute(final)
	DirAccess.rename_absolute(part, final)
	print("PACK downloaded ", p["id"], " ", p["version"], " (", size, " bytes)")
	_next()

func _next() -> void:
	if _queue.is_empty():
		finished.emit(true, "packs up to date"); return
	var p: Dictionary = _queue.pop_front()
	_current = {"stage": "pack", "pack": p}
	var url: String = p["url"]
	if not url.begins_with("http"): url = index_url.get_base_dir() + "/" + url  # relative to the index
	_http.download_file = ProjectSettings.globalize_path(DIR + "/" + p["id"] + ".zip.part")
	var err := _http.request(url)
	if err != OK: finished.emit(false, "%s: request failed %d" % [p["id"], err])

func _process(_dt: float) -> void:
	if _current.get("stage") == "pack":
		progress.emit(_current["pack"]["id"], _http.get_downloaded_bytes(), int(_current["pack"]["bytes"]))

func _add_with_requires(id: String, by_id: Dictionary, order: Array, depth: int) -> bool:
	if depth > 8 or not by_id.has(id): return false
	for r in by_id[id].get("requires", []):
		if not _add_with_requires(r, by_id, order, depth + 1): return false
	if not order.any(func(p): return p["id"] == id): order.append(by_id[id])
	return true

static func _file_size(path: String) -> int:
	var f := FileAccess.open(path, FileAccess.READ)
	return f.get_length() if f else -1
