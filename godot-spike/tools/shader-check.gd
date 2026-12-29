# Compile every shader in res://bjs (tools/bjs2godot.mjs output): a quad per shader on screen for two frames, then quit.
#   Godot --path godot-spike/project --script res://../tools/shader-check.gd   (errors are printed by the engine as SHADER ERROR)
extends SceneTree
var frames := 0
func _init():
	var cam := Camera3D.new(); root.add_child(cam); cam.position = Vector3(0, 0, 5)
	var d := DirAccess.open("res://bjs"); var n := 0
	for f in d.get_files():
		if not f.ends_with(".gdshader"): continue
		var sh: Shader = load("res://bjs/" + f)
		var m := ShaderMaterial.new(); m.shader = sh
		var mi := MeshInstance3D.new(); var q := QuadMesh.new(); mi.mesh = q; mi.material_override = m
		mi.position = Vector3((n % 10) - 5, (n / 10) - 3, 0); root.add_child(mi); n += 1
		print("CHECK ", f)
	print("shaders: ", n)
func _process(_d):
	frames += 1
	return frames > 3
