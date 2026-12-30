# Compile every .gdshader in res:// (= runtime/shaders) on a quad for a few frames; the engine prints SHADER ERROR lines.
#   Godot --path runtime/shaders --rendering-method mobile --resolution 64x64 --script res://tools/shader-check.gd [-- name-substring]
extends SceneTree
var frames := 0
func _init():
	var cam := Camera3D.new(); root.add_child(cam); cam.position = Vector3(0, 0, 5)
	var only := ""
	var args := OS.get_cmdline_user_args()
	if args.size() > 0: only = args[0]
	var d := DirAccess.open("res://"); var n := 0
	for f in d.get_files():
		if not f.ends_with(".gdshader") or (only != "" and f.find(only) < 0): continue
		print("CHECK ", f)
		var sh: Shader = load("res://" + f)
		var m := ShaderMaterial.new(); m.shader = sh
		var mi := MeshInstance3D.new(); var q := QuadMesh.new(); mi.mesh = q; mi.material_override = m
		mi.position = Vector3((n % 10) - 5, (n / 10) - 3, 0); root.add_child(mi); n += 1
	print("shaders: ", n)
func _process(_d):
	frames += 1
	return frames > 4
