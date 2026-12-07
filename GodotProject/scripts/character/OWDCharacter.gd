class_name OWDCharacter
extends CharacterBody3D

## Playable 3rd-person character with:
## - Walk, Run, Sprint (with stamina), Jump, Crouch, smooth limb animations
## - Animated vehicle enter/exit transition (opens door, blends into driver seat, remains visible)
## - Live modular character appearance customization (body scale, skin/hair colors, hairstyles, clothes, accessories)

signal prompt_changed(text: String)
signal mode_changed(in_vehicle: bool)

enum TransitionState { ON_FOOT, ENTERING_VEHICLE, SEATED, EXITING_VEHICLE }

var walk_speed: float = 2.6
var run_speed: float = 5.4
var sprint_speed: float = 8.4
var crouch_speed: float = 2.2
var jump_velocity: float = 5.6
var gravity: float = 16.0

var stamina: float = 100.0
var is_crouching: bool = false
var transition_state: int = TransitionState.ON_FOOT
var active_vehicle: OWDVehicle = null
var _transition_t: float = 0.0
var _transition_from: Transform3D
var _transition_to: Transform3D

var _visual_root: Node3D
var _torso_mesh: MeshInstance3D
var _head_mesh: MeshInstance3D
var _hair_root: Node3D
var _outerwear_root: Node3D
var _accessories_root: Node3D
var _arm_l: Node3D
var _arm_r: Node3D
var _leg_l: Node3D
var _leg_r: Node3D
var _anim_phase: float = 0.0

var _skin_mat: StandardMaterial3D
var _hair_mat: StandardMaterial3D
var _top_mat: StandardMaterial3D
var _bottom_mat: StandardMaterial3D
var _shoes_mat: StandardMaterial3D

var _cam_pivot: Node3D
var _follow_cam: Camera3D
var _cam_yaw: float = 0.0
var _cam_pitch: float = -0.22
var _nearby_vehicles: Array[OWDVehicle] = []


func _ready() -> void:
	_build_collision()
	_build_character_rig()
	_build_camera()
	apply_appearance(SaveManager.data["character"])


func _build_collision() -> void:
	var col := CollisionShape3D.new()
	var cap := CapsuleShape3D.new()
	cap.radius = 0.32
	cap.height = 1.76
	col.shape = cap
	col.position = Vector3(0.0, 0.88, 0.0)
	col.name = "BodyCollision"
	add_child(col)


func _build_character_rig() -> void:
	_visual_root = Node3D.new()
	_visual_root.name = "VisualRoot"
	add_child(_visual_root)

	_skin_mat = StandardMaterial3D.new()
	_skin_mat.roughness = 0.65
	_hair_mat = StandardMaterial3D.new()
	_hair_mat.roughness = 0.55
	_top_mat = StandardMaterial3D.new()
	_top_mat.roughness = 0.78
	_bottom_mat = StandardMaterial3D.new()
	_bottom_mat.roughness = 0.82
	_shoes_mat = StandardMaterial3D.new()
	_shoes_mat.roughness = 0.45

	# Torso
	_torso_mesh = _make_box(_visual_root, Vector3(0.42, 0.56, 0.24), Vector3(0.0, 1.15, 0.0), _top_mat)
	# Head
	_head_mesh = MeshInstance3D.new()
	var head_sphere := SphereMesh.new()
	head_sphere.radius = 0.145
	head_sphere.height = 0.29
	_head_mesh.mesh = head_sphere
	_head_mesh.position = Vector3(0.0, 1.59, 0.0)
	_head_mesh.material_override = _skin_mat
	_visual_root.add_child(_head_mesh)

	_hair_root = Node3D.new()
	_hair_root.position = Vector3(0.0, 1.59, 0.0)
	_visual_root.add_child(_hair_root)

	_outerwear_root = Node3D.new()
	_visual_root.add_child(_outerwear_root)

	_accessories_root = Node3D.new()
	_visual_root.add_child(_accessories_root)

	# Arms
	_arm_l = Node3D.new()
	_arm_l.position = Vector3(-0.28, 1.38, 0.0)
	_visual_root.add_child(_arm_l)
	_make_box(_arm_l, Vector3(0.12, 0.52, 0.12), Vector3(0.0, -0.24, 0.0), _top_mat)
	_make_box(_arm_l, Vector3(0.10, 0.14, 0.10), Vector3(0.0, -0.54, 0.0), _skin_mat)

	_arm_r = Node3D.new()
	_arm_r.position = Vector3(0.28, 1.38, 0.0)
	_visual_root.add_child(_arm_r)
	_make_box(_arm_r, Vector3(0.12, 0.52, 0.12), Vector3(0.0, -0.24, 0.0), _top_mat)
	_make_box(_arm_r, Vector3(0.10, 0.14, 0.10), Vector3(0.0, -0.54, 0.0), _skin_mat)

	# Legs & Shoes
	_leg_l = Node3D.new()
	_leg_l.position = Vector3(-0.12, 0.86, 0.0)
	_visual_root.add_child(_leg_l)
	_make_box(_leg_l, Vector3(0.16, 0.72, 0.16), Vector3(0.0, -0.36, 0.0), _bottom_mat)
	_make_box(_leg_l, Vector3(0.16, 0.12, 0.26), Vector3(0.0, -0.78, 0.05), _shoes_mat)

	_leg_r = Node3D.new()
	_leg_r.position = Vector3(0.12, 0.86, 0.0)
	_visual_root.add_child(_leg_r)
	_make_box(_leg_r, Vector3(0.16, 0.72, 0.16), Vector3(0.0, -0.36, 0.0), _bottom_mat)
	_make_box(_leg_r, Vector3(0.16, 0.12, 0.26), Vector3(0.0, -0.78, 0.05), _shoes_mat)


func _build_camera() -> void:
	_cam_pivot = Node3D.new()
	_cam_pivot.position = Vector3(0.0, 1.52, 0.0)
	add_child(_cam_pivot)

	_follow_cam = Camera3D.new()
	_follow_cam.position = Vector3(0.45, 0.35, -3.4)
	_follow_cam.rotation_degrees = Vector3(-8.0, 180.0, 0.0)
	_follow_cam.fov = 66.0
	_cam_pivot.add_child(_follow_cam)
	_follow_cam.make_current()


func register_vehicles(vehicles: Array[OWDVehicle]) -> void:
	_nearby_vehicles = vehicles


func activate_camera() -> void:
	_follow_cam.make_current()


func apply_appearance(cfg: Dictionary) -> void:
	var h_scale := clampf(float(cfg.get("height_scale", 1.0)), 0.88, 1.12)
	var b_scale := clampf(float(cfg.get("build_scale", 1.0)), 0.85, 1.20)
	_visual_root.scale = Vector3(b_scale, h_scale, b_scale)

	_skin_mat.albedo_color = Color(str(cfg.get("skin_color", "#e0b394")))
	_hair_mat.albedo_color = Color(str(cfg.get("hair_color", "#261c17")))
	_top_mat.albedo_color = Color(str(cfg.get("top_color", "#eae6df")))
	_bottom_mat.albedo_color = Color(str(cfg.get("bottom_color", "#2b4263")))
	_shoes_mat.albedo_color = Color(str(cfg.get("shoes_color", "#1a1a1d")))

	# Hair style
	_clear_children(_hair_root)
	var hair_style := str(cfg.get("hair_style", "medium"))
	if hair_style != "buzz":
		_make_box(_hair_root, Vector3(0.30, 0.12, 0.30), Vector3(0.0, 0.11, -0.01), _hair_mat)
	if hair_style == "medium":
		_make_box(_hair_root, Vector3(0.32, 0.22, 0.18), Vector3(0.0, -0.02, -0.09), _hair_mat)
	elif hair_style == "long":
		_make_box(_hair_root, Vector3(0.34, 0.44, 0.18), Vector3(0.0, -0.14, -0.10), _hair_mat)
	elif hair_style == "ponytail":
		_make_box(_hair_root, Vector3(0.11, 0.34, 0.11), Vector3(0.0, -0.04, -0.19), _hair_mat)

	# Outerwear (jacket / hoodie silhouette)
	_clear_children(_outerwear_root)
	var top_style := str(cfg.get("top_style", "jacket"))
	if top_style == "jacket" or top_style == "hoodie":
		var jacket_mat := _top_mat.duplicate()
		jacket_mat.albedo_color = _top_mat.albedo_color.darkened(0.15)
		_make_box(_outerwear_root, Vector3(0.46, 0.58, 0.27), Vector3(0.0, 1.15, -0.01), jacket_mat)
		if top_style == "hoodie":
			_make_box(_outerwear_root, Vector3(0.28, 0.14, 0.18), Vector3(0.0, 1.44, -0.12), jacket_mat)

	# Accessories (sunglasses, cap, watch)
	_clear_children(_accessories_root)
	if bool(cfg.get("has_sunglasses", false)):
		var glass_mat := StandardMaterial3D.new()
		glass_mat.albedo_color = Color(0.04, 0.04, 0.06)
		glass_mat.metallic = 0.9
		glass_mat.roughness = 0.08
		_make_box(_accessories_root, Vector3(0.24, 0.055, 0.05), Vector3(0.0, 1.61, 0.14), glass_mat)

	if bool(cfg.get("has_cap", false)):
		var cap_mat := StandardMaterial3D.new()
		cap_mat.albedo_color = Color(0.12, 0.14, 0.18)
		_make_box(_accessories_root, Vector3(0.31, 0.10, 0.32), Vector3(0.0, 1.71, 0.01), cap_mat)
		_make_box(_accessories_root, Vector3(0.26, 0.03, 0.18), Vector3(0.0, 1.67, 0.20), cap_mat)

	if bool(cfg.get("has_watch", true)):
		var watch_mat := StandardMaterial3D.new()
		watch_mat.albedo_color = Color("#d4af37")
		watch_mat.metallic = 0.95
		watch_mat.roughness = 0.15
		_make_box(_accessories_root, Vector3(0.135, 0.045, 0.135), Vector3(-0.28, 0.92, 0.0), watch_mat)


func _unhandled_input(event: InputEvent) -> void:
	if transition_state != TransitionState.ON_FOOT:
		return

	if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		_cam_yaw -= event.relative.x * 0.0035
		_cam_pitch = clampf(_cam_pitch - event.relative.y * 0.003, -0.75, 0.45)
	elif event.is_action_pressed("crouch"):
		is_crouching = not is_crouching
	elif event.is_action_pressed("interact"):
		var nearest := _find_nearest_vehicle(3.8)
		if nearest != null:
			begin_enter_vehicle(nearest)


func begin_enter_vehicle(vehicle: OWDVehicle) -> void:
	if transition_state != TransitionState.ON_FOOT:
		return
	active_vehicle = vehicle
	transition_state = TransitionState.ENTERING_VEHICLE
	_transition_t = 0.0
	_transition_from = global_transform
	_transition_to = vehicle.get_seat_global_transform()
	vehicle.set_door_left_open(true)
	$BodyCollision.disabled = true
	if not vehicle.exit_requested.is_connected(begin_exit_vehicle):
		vehicle.exit_requested.connect(begin_exit_vehicle)
	prompt_changed.emit("")


func begin_exit_vehicle() -> void:
	if transition_state != TransitionState.SEATED or active_vehicle == null:
		return
	active_vehicle.set_player_driving(false)
	active_vehicle.set_door_left_open(true)
	var world_xf := global_transform
	reparent(active_vehicle.get_parent(), true)
	global_transform = world_xf
	_transition_from = world_xf
	_transition_to = active_vehicle.get_entry_global_transform()
	_transition_t = 0.0
	transition_state = TransitionState.EXITING_VEHICLE
	activate_camera()


func _physics_process(delta: float) -> void:
	if transition_state == TransitionState.ENTERING_VEHICLE:
		_transition_t += delta / 0.55
		_transition_to = active_vehicle.get_seat_global_transform()
		global_transform = _transition_from.interpolate_with(_transition_to, smoothstep(0.0, 1.0, clampf(_transition_t, 0.0, 1.0)))
		if _transition_t >= 1.0:
			reparent(active_vehicle.get_seat_node(), false)
			transform = Transform3D.IDENTITY
			_set_seated_pose(true)
			active_vehicle.set_door_left_open(false)
			active_vehicle.set_player_driving(true)
			transition_state = TransitionState.SEATED
			mode_changed.emit(true)
		return

	if transition_state == TransitionState.EXITING_VEHICLE:
		_transition_t += delta / 0.5
		_transition_to = active_vehicle.get_entry_global_transform()
		global_transform = _transition_from.interpolate_with(_transition_to, smoothstep(0.0, 1.0, clampf(_transition_t, 0.0, 1.0)))
		if _transition_t >= 1.0:
			_set_seated_pose(false)
			active_vehicle.set_door_left_open(false)
			$BodyCollision.disabled = false
			active_vehicle = null
			transition_state = TransitionState.ON_FOOT
			mode_changed.emit(false)
		return

	if transition_state == TransitionState.SEATED:
		return

	# On-foot locomotion
	_cam_pivot.rotation = Vector3(_cam_pitch, _cam_yaw, 0.0)
	if not is_on_floor():
		velocity.y -= gravity * delta

	if Input.is_action_just_pressed("jump_or_handbrake") and is_on_floor():
		velocity.y = jump_velocity
		is_crouching = false

	var input_vec := Vector2(
		Input.get_action_strength("move_right") - Input.get_action_strength("move_left"),
		Input.get_action_strength("move_forward") - Input.get_action_strength("move_backward")
	)
	var cam_basis := Basis(Vector3.UP, _cam_yaw)
	var move_dir := (cam_basis.z * input_vec.y - cam_basis.x * input_vec.x).normalized()

	var is_sprinting := Input.is_action_pressed("sprint") and move_dir.length() > 0.1 and stamina > 4.0 and not is_crouching
	var target_speed := run_speed
	if is_crouching:
		target_speed = crouch_speed
		stamina = minf(100.0, stamina + 16.0 * delta)
	elif is_sprinting:
		target_speed = sprint_speed
		stamina = maxf(0.0, stamina - 20.0 * delta)
	else:
		stamina = minf(100.0, stamina + 14.0 * delta)

	if move_dir.length() > 0.05:
		velocity.x = move_toward(velocity.x, move_dir.x * target_speed, delta * 24.0)
		velocity.z = move_toward(velocity.z, move_dir.z * target_speed, delta * 24.0)
		var target_yaw := atan2(move_dir.x, move_dir.z)
		_visual_root.rotation.y = lerp_angle(_visual_root.rotation.y, target_yaw, delta * 10.0)
	else:
		velocity.x = move_toward(velocity.x, 0.0, delta * 22.0)
		velocity.z = move_toward(velocity.z, 0.0, delta * 22.0)

	move_and_slide()
	_animate_limbs(delta)

	# Nearby vehicle prompt
	var nearest := _find_nearest_vehicle(3.8)
	if nearest != null:
		prompt_changed.emit("[E / F] Entrer dans le vehicule  |  [G] Garage  |  [P] Editeur perso")
	else:
		prompt_changed.emit("")


func _animate_limbs(delta: float) -> void:
	var horiz_speed := Vector2(velocity.x, velocity.z).length()
	if horiz_speed > 0.25 and is_on_floor():
		_anim_phase += delta * (4.0 + horiz_speed * 1.4)
		var swing := sin(_anim_phase) * clampf(horiz_speed / sprint_speed, 0.25, 0.9) * 0.65
		_leg_l.rotation.x = swing
		_leg_r.rotation.x = -swing
		_arm_l.rotation.x = -swing * 0.8
		_arm_r.rotation.x = swing * 0.8
	else:
		_leg_l.rotation.x = lerpf(_leg_l.rotation.x, 0.0, delta * 10.0)
		_leg_r.rotation.x = lerpf(_leg_r.rotation.x, 0.0, delta * 10.0)
		_arm_l.rotation.x = lerpf(_arm_l.rotation.x, 0.0, delta * 10.0)
		_arm_r.rotation.x = lerpf(_arm_r.rotation.x, 0.0, delta * 10.0)

	_visual_root.position.y = lerpf(_visual_root.position.y, -0.25 if is_crouching else 0.0, delta * 10.0)


func _set_seated_pose(seated: bool) -> void:
	_visual_root.rotation = Vector3.ZERO
	if seated:
		_visual_root.position = Vector3(0.0, -0.52, 0.0)
		_leg_l.rotation.x = -1.35
		_leg_r.rotation.x = -1.35
		_arm_l.rotation.x = -0.85
		_arm_r.rotation.x = -0.85
	else:
		_visual_root.position = Vector3.ZERO
		_leg_l.rotation.x = 0.0
		_leg_r.rotation.x = 0.0
		_arm_l.rotation.x = 0.0
		_arm_r.rotation.x = 0.0


func _find_nearest_vehicle(max_dist: float) -> OWDVehicle:
	var best: OWDVehicle = null
	var best_d := max_dist
	for v in _nearby_vehicles:
		if is_instance_valid(v):
			var d := global_position.distance_to(v.global_position)
			if d < best_d:
				best_d = d
				best = v
	return best


func _make_box(parent: Node3D, sz: Vector3, pos: Vector3, mat: Material) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	var bm := BoxMesh.new()
	bm.size = sz
	mi.mesh = bm
	mi.position = pos
	mi.material_override = mat
	parent.add_child(mi)
	return mi


func _clear_children(node: Node) -> void:
	for c in node.get_children():
		c.queue_free()
