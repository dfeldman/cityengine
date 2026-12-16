extends Camera3D
# Free-fly camera: WASD/QE move, right mouse look (or captured with Tab), shift fast.
var yaw := 0.0
var pitch := -0.5
var speed := 60.0
func _ready() -> void:
	rotation = Vector3(pitch, yaw, 0)
func _unhandled_input(e: InputEvent) -> void:
	if e is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		yaw -= e.relative.x * 0.003
		pitch = clamp(pitch - e.relative.y * 0.003, -1.5, 1.5)
		rotation = Vector3(pitch, yaw, 0)
	elif e is InputEventKey and e.pressed and e.keycode == KEY_TAB:
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if Input.mouse_mode == Input.MOUSE_MODE_CAPTURED else Input.MOUSE_MODE_CAPTURED
func _process(dt: float) -> void:
	var d := Vector3.ZERO
	if Input.is_key_pressed(KEY_W): d.z -= 1
	if Input.is_key_pressed(KEY_S): d.z += 1
	if Input.is_key_pressed(KEY_A): d.x -= 1
	if Input.is_key_pressed(KEY_D): d.x += 1
	if Input.is_key_pressed(KEY_E): d.y += 1
	if Input.is_key_pressed(KEY_Q): d.y -= 1
	var s := speed * (4.0 if Input.is_key_pressed(KEY_SHIFT) else 1.0)
	position += global_transform.basis * d * s * dt
