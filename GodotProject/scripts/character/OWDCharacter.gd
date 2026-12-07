class_name OWDCharacter
extends CharacterBody3D

## Playable 3rd-person realistic 3D character powered by rigged Mixamo GLB:
## - Real 3D articulated human mesh with skeletal Idle / Walk / Run animations (cross-faded)
## - Walk, Run, Sprint (with stamina), Jump, Crouch
## - Animated vehicle enter/exit transition into driver seat
## - Live appearance customization (height, build, outfit tint, visor/accent color)

signal prompt_changed(text: String)
signal mode_changed(in_vehicle: bool)

enum TransitionState { ON_FOOT, ENTERING_VEHICLE, SEATED, EXITING_VEHICLE }

const CHARACTER_GLB_PATH := "res://assets/models/characters/soldier.glb"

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
var _model_holder: Node3D
var _anim_player: AnimationPlayer
var _current_anim: String = ""
var _body_meshes: Array[MeshInstance3D] = []

var _cam_pivot: Node3D
var _follow_cam: Camera3D
var _cam_yaw: float = 0.0
var _cam_pitch: float = -0.20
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
	cap.height = 1.80
	col.shape = cap
	col.position = Vector3(0.0, 0.90, 0.0)
	col.name = "BodyCollision"
	add_child(col)


func _build_character_rig() -> void:
	_visual_root = Node3D.new()
	_visual_root.name = "VisualRoot"
	add_child(_visual_root)

	_model_holder = Node3D.new()
	_model_holder.name = "ModelHolder"
	# Soldier.glb faces -Z by default; rotate 180 deg so forward matches +Z
	_model_holder.rotation.y = PI
	_visual_root.add_child(_model_holder)

	if ResourceLoader.exists(CHARACTER_GLB_PATH):
		var packed := load(CHARACTER_GLB_PATH) as PackedScene
		if packed != null:
			var model := packed.instantiate()
			model.name = "HumanRig"
			_model_holder.add_child(model)
			_setup_rig_nodes(model)


func _setup_rig_nodes(root: Node) -> void:
	var stack: Array[Node] = [root]
	while not stack.is_empty():
		var node: Node = stack.pop_back()
		for child in node.get_children():
			stack.append(child)
		if node is AnimationPlayer:
			_anim_player = node as AnimationPlayer
		elif node is MeshInstance3D:
			var mi := node as MeshInstance3D
			mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
			_body_meshes.append(mi)

	if _anim_player != null:
		for anim_name in _anim_player.get_animation_list():
			var anim := _anim_player.get_animation(anim_name)
			if anim != null and anim_name != "TPose":
				anim.loop_mode = Animation.LOOP_LINEAR
		_play_anim("Idle")


func _play_anim(anim_name: String, speed_scale: float = 1.0) -> void:
	if _anim_player == null:
		return
	if not _anim_player.has_animation(anim_name):
		return
	_anim_player.speed_scale = speed_scale
	if _current_anim != anim_name:
		_anim_player.play(anim_name, 0.22)
		_current_anim = anim_name


func _build_camera() -> void:
	_cam_pivot = Node3D.new()
	_cam_pivot.position = Vector3(0.0, 1.56, 0.0)
	add_child(_cam_pivot)

	_follow_cam = Camera3D.new()
	_follow_cam.position = Vector3(0.45, 0.30, -3.2)
	_follow_cam.rotation_degrees = Vector3(-7.0, 180.0, 0.0)
	_follow_cam.fov = 64.0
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

	# Tint the rigged character's outfit & visor PBR materials smoothly while keeping textures
	var top_col := Color(str(cfg.get("top_color", "#eae6df")))
	var visor_col := Color(str(cfg.get("bottom_color", "#2b4263")))
	for mi in _body_meshes:
		if mi.mesh == null:
			continue
		for s in range(mi.mesh.get_surface_count()):
			var base_mat := mi.get_active_material(s)
			if base_mat is StandardMaterial3D:
				var mat := base_mat.duplicate() as StandardMaterial3D
				if "visor" in mi.name.to_lower() or "visor" in mat.resource_name.to_lower():
					mat.albedo_color = visor_col
					mat.metallic = 0.85
					mat.roughness = 0.12
				else:
					mat.albedo_color = Color.WHITE.lerp(top_col, 0.45)
				mi.set_surface_override_material(s, mat)


func _unhandled_input(event: InputEvent) -> void:
	if transition_state != TransitionState.ON_FOOT:
		return

	if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		_cam_yaw -= event.relative.x * 0.0035
		_cam_pitch = clampf(_cam_pitch - event.relative.y * 0.003, -0.75, 0.45)
	elif event.is_action_pressed("crouch"):
		is_crouching = not is_crouching
	elif event.is_action_pressed("interact"):
		var nearest := _find_nearest_vehicle(4.0)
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
	_visual_root.visible = true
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
		_transition_t += delta / 0.50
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
		_transition_t += delta / 0.45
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
		# Hide driver mesh in cockpit camera so it never clips the camera view
		if active_vehicle != null:
			_visual_root.visible = active_vehicle.camera_mode != OWDVehicle.CameraMode.INTERIOR_COCKPIT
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
	_update_locomotion_animation(delta)

	var nearest := _find_nearest_vehicle(4.0)
	if nearest != null:
		prompt_changed.emit("[E / F] Entrer dans la Ferrari  |  [G] Garage  |  [P] Editeur perso")
	else:
		prompt_changed.emit("")


func _update_locomotion_animation(delta: float) -> void:
	var horiz_speed := Vector2(velocity.x, velocity.z).length()
	if horiz_speed > 5.8:
		_play_anim("Run", clampf(horiz_speed / 6.8, 0.9, 1.35))
	elif horiz_speed > 0.35:
		_play_anim("Walk", clampf(horiz_speed / 3.2, 0.75, 1.4))
	else:
		_play_anim("Idle", 1.0)

	_visual_root.position.y = lerpf(_visual_root.position.y, -0.26 if is_crouching else 0.0, delta * 10.0)


func _set_seated_pose(seated: bool) -> void:
	_visual_root.rotation = Vector3.ZERO
	if seated:
		_visual_root.position = Vector3(0.0, -0.68, -0.05)
		_play_anim("Idle", 0.5)
	else:
		_visual_root.visible = true
		_visual_root.position = Vector3.ZERO
		_play_anim("Idle", 1.0)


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
