class_name OWDVehicle
extends VehicleBody3D

## Realistic Godot 4 VehicleBody3D powered by a real high-detail 3D supercar (.glb):
## - Real Ferrari 458 Italia 3D mesh with interior, dashboard, steering wheel, glass, brake rotors & rims
## - Actual .glb wheels reparented onto VehicleWheel3D for realistic steering, spinning & suspension travel
## - Auto / Manual 6-speed gearbox, handbrake drift physics, dynamic weather tire grip
## - Functional SpotLight3D headlights + dynamic brake lights + underglow neons
## - 4 cameras (Exterior Chase, Close, Interior Cockpit, Hood)
## - Real-time 3D Garage customization (clearcoat paint, tint, rims, spoilers, splitters, skirts, ride height, perfs)

signal exit_requested()
signal drift_score_changed(combo: float, total: float)

enum CameraMode { EXTERIOR_CHASE, EXTERIOR_CLOSE, INTERIOR_COCKPIT, HOOD_CAM }

const VEHICLE_GLB_PATH := "res://assets/models/vehicles/ferrari.glb"

var is_player_driving: bool = false
var engine_running: bool = false
var manual_transmission: bool = false
var current_gear: int = 1
var current_rpm: float = 950.0
var max_rpm: float = 8800.0
var speed_kmh: float = 0.0
var health: float = 100.0
var camera_mode: int = CameraMode.EXTERIOR_CHASE

var door_left_open: bool = false
var trunk_open: bool = false

var drift_combo: float = 0.0
var drift_total: float = 0.0
var _drift_grace: float = 0.0

var base_engine_force: float = 460.0
var base_brake_force: float = 20.0
var base_max_steer: float = 0.46
var base_friction_slip: float = 3.2

var _wheels: Array[VehicleWheel3D] = []
var _body_paint_mat: StandardMaterial3D
var _accent_mat: StandardMaterial3D
var _glass_mat: StandardMaterial3D
var _rim_mat: StandardMaterial3D
var _taillight_mat: StandardMaterial3D
var _headlight_mat: StandardMaterial3D
var _neon_lights: Array[OmniLight3D] = []
var _headlights: Array[SpotLight3D] = []

var _visual_root: Node3D
var _spoiler_root: Node3D
var _bumper_root: Node3D
var _skirts_root: Node3D
var _steering_wheel: Node3D
var _steering_base_rot: Vector3 = Vector3.ZERO
var _seat_driver_marker: Marker3D
var _entry_driver_marker: Marker3D

var _cam_pivot: Node3D
var _chase_cam: Camera3D
var _cockpit_cam: Camera3D
var _hood_cam: Camera3D
var _cam_yaw: float = 0.0
var _cam_pitch: float = -0.18


func _ready() -> void:
	mass = 1380.0
	center_of_mass_mode = RigidBody3D.CENTER_OF_MASS_MODE_CUSTOM
	center_of_mass = Vector3(0.0, -0.32, 0.08)
	contact_monitor = true
	max_contacts_reported = 4
	body_entered.connect(_on_body_collision)

	_init_materials()
	_build_vehicle_geometry()
	_build_wheels()
	_build_cameras()
	apply_customization(SaveManager.data["vehicle"])


func _init_materials() -> void:
	_body_paint_mat = StandardMaterial3D.new()
	_body_paint_mat.albedo_color = Color("#c81018")
	_body_paint_mat.metallic = 0.85
	_body_paint_mat.roughness = 0.14
	_body_paint_mat.clearcoat_enabled = true
	_body_paint_mat.clearcoat = 1.0
	_body_paint_mat.clearcoat_roughness = 0.04

	_accent_mat = StandardMaterial3D.new()
	_accent_mat.albedo_color = Color("#14161a")
	_accent_mat.metallic = 0.45
	_accent_mat.roughness = 0.28
	_accent_mat.clearcoat_enabled = true
	_accent_mat.clearcoat = 0.6

	_glass_mat = StandardMaterial3D.new()
	_glass_mat.albedo_color = Color(0.04, 0.06, 0.09, 0.48)
	_glass_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	_glass_mat.roughness = 0.03
	_glass_mat.metallic = 0.35
	_glass_mat.clearcoat_enabled = true
	_glass_mat.clearcoat = 1.0

	_rim_mat = StandardMaterial3D.new()
	_rim_mat.albedo_color = Color("#d8dde6")
	_rim_mat.metallic = 0.94
	_rim_mat.roughness = 0.14

	_headlight_mat = StandardMaterial3D.new()
	_headlight_mat.albedo_color = Color(1.0, 0.98, 0.92)
	_headlight_mat.emission_enabled = true
	_headlight_mat.emission = Color(1.0, 0.97, 0.88)
	_headlight_mat.emission_energy_multiplier = 4.5

	_taillight_mat = StandardMaterial3D.new()
	_taillight_mat.albedo_color = Color(0.85, 0.04, 0.04)
	_taillight_mat.emission_enabled = true
	_taillight_mat.emission = Color(1.0, 0.05, 0.03)
	_taillight_mat.emission_energy_multiplier = 2.8


func _build_vehicle_geometry() -> void:
	# Realistic low-profile collision shape matching Ferrari 458 bounds (2.10 x 0.95 x 4.52)
	var col := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = Vector3(2.04, 0.88, 4.46)
	col.shape = box
	col.position = Vector3(0.0, 0.66, 0.0)
	add_child(col)

	_visual_root = Node3D.new()
	_visual_root.name = "VehicleModelRoot"
	# Ferrari GLB faces -Z; rotate 180 deg so front faces +Z (VehicleBody3D forward)
	_visual_root.rotation.y = PI
	add_child(_visual_root)

	if ResourceLoader.exists(VEHICLE_GLB_PATH):
		var packed := load(VEHICLE_GLB_PATH) as PackedScene
		if packed != null:
			var model := packed.instantiate()
			model.name = "Ferrari458"
			_visual_root.add_child(model)
			_bind_glb_materials_and_parts(model)

	# Functional SpotLight3D headlights
	for side_x in [-0.72, 0.72]:
		var spot := SpotLight3D.new()
		spot.position = Vector3(side_x, 0.62, 2.05)
		spot.rotation_degrees = Vector3(-6.0, 180.0, 0.0)
		spot.light_color = Color(1.0, 0.97, 0.90)
		spot.light_energy = 5.5
		spot.spot_range = 42.0
		spot.spot_angle = 36.0
		spot.spot_attenuation = 1.4
		spot.shadow_enabled = false
		add_child(spot)
		_headlights.append(spot)

	# Modular customization attachment roots
	_spoiler_root = Node3D.new()
	_spoiler_root.name = "SpoilerRoot"
	add_child(_spoiler_root)

	_bumper_root = Node3D.new()
	_bumper_root.name = "BumperRoot"
	add_child(_bumper_root)

	_skirts_root = Node3D.new()
	_skirts_root.name = "SkirtsRoot"
	add_child(_skirts_root)

	# Underglow neon lights
	for offset in [Vector3(0.0, 0.16, 1.4), Vector3(0.0, 0.16, -1.4), Vector3(-0.92, 0.16, 0.0), Vector3(0.92, 0.16, 0.0)]:
		var light := OmniLight3D.new()
		light.position = offset
		light.omni_range = 3.4
		light.light_energy = 3.2
		light.visible = false
		add_child(light)
		_neon_lights.append(light)

	# Driver seat & entry markers aligned with Ferrari LHD cockpit (+X is left when facing +Z)
	_seat_driver_marker = Marker3D.new()
	_seat_driver_marker.position = Vector3(0.36, 0.44, -0.04)
	add_child(_seat_driver_marker)

	_entry_driver_marker = Marker3D.new()
	_entry_driver_marker.position = Vector3(1.62, 0.12, 0.05)
	add_child(_entry_driver_marker)


func _bind_glb_materials_and_parts(root: Node) -> void:
	var stack: Array[Node] = [root]
	while not stack.is_empty():
		var node: Node = stack.pop_back()
		for child in node.get_children():
			stack.append(child)

		if node.name == "steering_wheel" and node is Node3D:
			_steering_wheel = node
			_steering_base_rot = _steering_wheel.rotation

		if node is MeshInstance3D:
			var mi := node as MeshInstance3D
			mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_ON
			if mi.mesh == null:
				continue
			var surf_count := mi.mesh.get_surface_count()
			for s in range(surf_count):
				var mat := mi.get_active_material(s)
				var mat_name := mat.resource_name if mat != null else ""
				var n_low := mi.name.to_lower()
				if mat_name == "Body_Color" or n_low == "body":
					mi.set_surface_override_material(s, _body_paint_mat)
				elif mat_name == "Glass_Gray" or n_low == "glass":
					mi.set_surface_override_material(s, _glass_mat)
				elif mat_name == "Taillight_Glass" or n_low == "lights_red":
					mi.set_surface_override_material(s, _taillight_mat)
				elif mat_name == "Projector_Glass" or n_low == "lights":
					mi.set_surface_override_material(s, _headlight_mat)
				elif mat_name == "Carbon_Fiber" or "carbon" in n_low:
					mi.set_surface_override_material(s, _accent_mat)
				elif "rim" in n_low or mat_name == "metal_chrome":
					mi.set_surface_override_material(s, _rim_mat)


func _build_wheels() -> void:
	# Exact Ferrari 458 wheel positions after 180 deg Y rotation (front = +Z, left = +X)
	var wheel_specs := [
		{"name": "WheelFL", "glb": "wheel_fl", "pos": Vector3(0.84, 0.36, 1.155), "steer": true, "traction": false},
		{"name": "WheelFR", "glb": "wheel_fr", "pos": Vector3(-0.83, 0.36, 1.155), "steer": true, "traction": false},
		{"name": "WheelRL", "glb": "wheel_rl", "pos": Vector3(0.82, 0.36, -1.495), "steer": false, "traction": true},
		{"name": "WheelRR", "glb": "wheel_rr", "pos": Vector3(-0.82, 0.36, -1.495), "steer": false, "traction": true},
	]

	for spec in wheel_specs:
		var w := VehicleWheel3D.new()
		w.name = spec["name"]
		w.position = spec["pos"]
		w.use_as_steering = spec["steer"]
		w.use_as_traction = spec["traction"]
		w.wheel_radius = 0.36
		w.wheel_rest_length = 0.14
		w.wheel_friction_slip = base_friction_slip
		w.suspension_travel = 0.18
		w.suspension_stiffness = 52.0
		w.damping_compression = 3.4
		w.damping_relaxation = 4.0
		add_child(w)

		# Reparent the real Ferrari 3D wheel mesh directly onto VehicleWheel3D
		var glb_wheel := _find_node_by_name(_visual_root, spec["glb"])
		if glb_wheel != null and glb_wheel is Node3D:
			var w_holder := Node3D.new()
			w_holder.name = "WheelVisual"
			w_holder.rotation.y = PI
			w.add_child(w_holder)
			glb_wheel.get_parent().remove_child(glb_wheel)
			w_holder.add_child(glb_wheel)
			(glb_wheel as Node3D).position = Vector3.ZERO

		_wheels.append(w)


func _find_node_by_name(root: Node, target_name: String) -> Node:
	if root == null:
		return null
	if root.name == target_name:
		return root
	for child in root.get_children():
		var found := _find_node_by_name(child, target_name)
		if found != null:
			return found
	return null


func _build_cameras() -> void:
	_cam_pivot = Node3D.new()
	_cam_pivot.position = Vector3(0.0, 1.25, 0.0)
	add_child(_cam_pivot)

	_chase_cam = Camera3D.new()
	_chase_cam.position = Vector3(0.0, 1.15, -5.2)
	_chase_cam.rotation_degrees = Vector3(-10.0, 180.0, 0.0)
	_chase_cam.fov = 66.0
	_cam_pivot.add_child(_chase_cam)

	_cockpit_cam = Camera3D.new()
	_cockpit_cam.position = Vector3(0.35, 0.95, -0.02)
	_cockpit_cam.rotation_degrees = Vector3(-2.0, 180.0, 0.0)
	_cockpit_cam.fov = 72.0
	add_child(_cockpit_cam)

	_hood_cam = Camera3D.new()
	_hood_cam.position = Vector3(0.0, 0.96, 0.72)
	_hood_cam.rotation_degrees = Vector3(-2.0, 180.0, 0.0)
	_hood_cam.fov = 72.0
	add_child(_hood_cam)


func set_player_driving(active: bool) -> void:
	is_player_driving = active
	engine_running = active
	if active:
		activate_camera()
	else:
		engine_force = 0.0
		brake = 10.0


func activate_camera() -> void:
	match camera_mode:
		CameraMode.EXTERIOR_CHASE:
			_chase_cam.position = Vector3(0.0, 1.15, -5.2)
			_chase_cam.make_current()
		CameraMode.EXTERIOR_CLOSE:
			_chase_cam.position = Vector3(0.0, 0.92, -3.9)
			_chase_cam.make_current()
		CameraMode.INTERIOR_COCKPIT:
			_cockpit_cam.make_current()
		CameraMode.HOOD_CAM:
			_hood_cam.make_current()


func cycle_camera_mode() -> void:
	camera_mode = (camera_mode + 1) % 4
	activate_camera()


func get_seat_global_transform() -> Transform3D:
	return _seat_driver_marker.global_transform


func get_entry_global_transform() -> Transform3D:
	return _entry_driver_marker.global_transform


func get_seat_node() -> Node3D:
	return _seat_driver_marker


func set_door_left_open(open: bool) -> void:
	door_left_open = open


func toggle_trunk() -> void:
	trunk_open = not trunk_open


func apply_customization(cfg: Dictionary) -> void:
	var primary := Color(str(cfg.get("primary_color", "#c81018")))
	var secondary := Color(str(cfg.get("secondary_color", "#14161a")))
	var finish_key := str(cfg.get("finish", "metallic"))
	var finish: Dictionary = ContentRegistry.PAINT_FINISHES.get(finish_key, ContentRegistry.PAINT_FINISHES["metallic"])

	_body_paint_mat.albedo_color = primary
	_body_paint_mat.metallic = float(finish["metallic"])
	_body_paint_mat.roughness = float(finish["roughness"])
	_body_paint_mat.clearcoat = float(finish["clearcoat"])
	_body_paint_mat.clearcoat_enabled = float(finish["clearcoat"]) > 0.01
	_accent_mat.albedo_color = secondary

	# Window tint
	var tint := clampf(float(cfg.get("window_tint", 0.35)), 0.0, 1.0)
	_glass_mat.albedo_color = Color(0.03, 0.05, 0.08, lerpf(0.24, 0.90, tint))

	# Neon underglow
	var neon_on := bool(cfg.get("neon_enabled", false))
	var neon_col := Color(str(cfg.get("neon_color", "#00d9ff")))
	for l in _neon_lights:
		l.visible = neon_on
		l.light_color = neon_col

	# Rim style (recolors real Ferrari rims)
	var rim_style := str(cfg.get("rims", "multispoke"))
	match rim_style:
		"track_gold": _rim_mat.albedo_color = Color("#d4af37")
		"deep_dish": _rim_mat.albedo_color = Color("#1c1f26")
		"multispoke": _rim_mat.albedo_color = Color("#dde3ec")
		_: _rim_mat.albedo_color = Color("#8f97a6")

	# Spoiler 3D swap (contoured GT / carbon aero wings)
	_clear_children(_spoiler_root)
	var spoiler := str(cfg.get("spoiler", "none"))
	if spoiler == "lip":
		_add_aero_blade(_spoiler_root, Vector3(1.56, 0.04, 0.14), Vector3(0.0, 0.90, -2.14), _accent_mat, "LipSpoiler")
	elif spoiler == "gt_wing":
		_add_aero_blade(_spoiler_root, Vector3(0.04, 0.24, 0.16), Vector3(-0.54, 0.99, -2.06), _accent_mat, "WingStrutL")
		_add_aero_blade(_spoiler_root, Vector3(0.04, 0.24, 0.16), Vector3(0.54, 0.99, -2.06), _accent_mat, "WingStrutR")
		_add_aero_blade(_spoiler_root, Vector3(1.86, 0.035, 0.24), Vector3(0.0, 1.12, -2.10), _accent_mat, "WingBlade")
		_add_aero_blade(_spoiler_root, Vector3(0.025, 0.14, 0.26), Vector3(-0.93, 1.12, -2.10), _body_paint_mat, "EndplateL")
		_add_aero_blade(_spoiler_root, Vector3(0.025, 0.14, 0.26), Vector3(0.93, 1.12, -2.10), _body_paint_mat, "EndplateR")
	elif spoiler == "drift_wing":
		_add_aero_blade(_spoiler_root, Vector3(0.04, 0.36, 0.18), Vector3(-0.62, 1.05, -2.08), _accent_mat, "DriftStrutL")
		_add_aero_blade(_spoiler_root, Vector3(0.04, 0.36, 0.18), Vector3(0.62, 1.05, -2.08), _accent_mat, "DriftStrutR")
		_add_aero_blade(_spoiler_root, Vector3(2.02, 0.04, 0.30), Vector3(0.0, 1.24, -2.12), _accent_mat, "DriftBlade")
		_add_aero_blade(_spoiler_root, Vector3(0.025, 0.18, 0.32), Vector3(-1.01, 1.24, -2.12), _body_paint_mat, "DriftEndL")
		_add_aero_blade(_spoiler_root, Vector3(0.025, 0.18, 0.32), Vector3(1.01, 1.24, -2.12), _body_paint_mat, "DriftEndR")

	# Front Aero Splitter
	_clear_children(_bumper_root)
	var bumper := str(cfg.get("front_bumper", "stock"))
	if bumper == "sport":
		_add_aero_blade(_bumper_root, Vector3(1.92, 0.035, 0.20), Vector3(0.0, 0.17, 2.22), _accent_mat, "SportSplitter")
	elif bumper == "race_splitter":
		_add_aero_blade(_bumper_root, Vector3(2.04, 0.035, 0.32), Vector3(0.0, 0.15, 2.28), _accent_mat, "RaceSplitter")

	# Side Skirts
	_clear_children(_skirts_root)
	var skirts := str(cfg.get("side_skirts", "stock"))
	if skirts == "aero" or skirts == "widebody":
		var w_ext := 0.08 if skirts == "aero" else 0.14
		_add_aero_blade(_skirts_root, Vector3(w_ext, 0.04, 1.92), Vector3(-1.02, 0.17, -0.15), _accent_mat, "SkirtL")
		_add_aero_blade(_skirts_root, Vector3(w_ext, 0.04, 1.92), Vector3(1.02, 0.17, -0.15), _accent_mat, "SkirtR")

	# Performance & Ride Height recalculation
	var eng_lvl := int(cfg.get("engine_level", 1))
	var turbo_lvl := int(cfg.get("turbo_level", 1))
	var brake_lvl := int(cfg.get("brakes_level", 1))
	var susp_lvl := int(cfg.get("suspension_level", 1))
	var tire_lvl := int(cfg.get("tires_level", 1))
	var ride_h := clampf(float(cfg.get("ride_height", 0.0)), -0.07, 0.07)

	base_engine_force = 440.0 + (eng_lvl - 1) * 95.0 + (turbo_lvl - 1) * 75.0
	base_brake_force = 18.0 + (brake_lvl - 1) * 4.5
	base_friction_slip = 3.0 + (tire_lvl - 1) * 0.35

	for w in _wheels:
		w.wheel_rest_length = clampf(0.14 + ride_h, 0.06, 0.22)
		w.suspension_stiffness = 48.0 + (susp_lvl - 1) * 10.0
		w.wheel_friction_slip = base_friction_slip


func _unhandled_input(event: InputEvent) -> void:
	if not is_player_driving:
		return

	if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		_cam_yaw -= event.relative.x * 0.0035
		_cam_pitch = clampf(_cam_pitch - event.relative.y * 0.003, -0.50, 0.18)
	elif event.is_action_pressed("camera_cycle"):
		cycle_camera_mode()
	elif event.is_action_pressed("toggle_transmission"):
		manual_transmission = not manual_transmission
	elif event.is_action_pressed("shift_up") and manual_transmission:
		current_gear = mini(current_gear + 1, 6)
	elif event.is_action_pressed("shift_down") and manual_transmission:
		current_gear = maxi(current_gear - 1, -1)
	elif event.is_action_pressed("toggle_trunk"):
		toggle_trunk()
	elif event.is_action_pressed("interact"):
		exit_requested.emit()


func _physics_process(delta: float) -> void:
	speed_kmh = linear_velocity.length() * 3.6
	var weather_grip := TimeWeather.get_tire_grip_multiplier()

	# Auto headlights intensify at dusk/night
	var is_dark := TimeWeather.time_of_day < 6.5 or TimeWeather.time_of_day > 18.0
	for spot in _headlights:
		spot.visible = is_dark or is_player_driving
		spot.light_energy = 8.5 if is_dark else 2.2

	if not is_player_driving:
		engine_force = 0.0
		steering = move_toward(steering, 0.0, delta * 3.0)
		_taillight_mat.emission_energy_multiplier = 1.6
		return

	var throttle := Input.get_action_strength("move_forward")
	var reverse_brake := Input.get_action_strength("move_backward")
	var steer_input := Input.get_action_strength("move_left") - Input.get_action_strength("move_right")
	var handbrake := Input.is_action_pressed("jump_or_handbrake")

	# Speed-sensitive steering
	var speed_factor := clampf(1.0 - (speed_kmh / 260.0), 0.28, 1.0)
	steering = move_toward(steering, steer_input * base_max_steer * speed_factor, delta * 3.8)
	if _steering_wheel != null:
		_steering_wheel.rotation = _steering_base_rot + Vector3(0.0, steering * 4.2, 0.0)

	# Automatic gear selection
	if not manual_transmission:
		if reverse_brake > 0.2 and linear_velocity.dot(global_transform.basis.z) < 0.8:
			current_gear = -1
		elif current_gear <= 0 and throttle > 0.1:
			current_gear = 1
		elif current_gear > 0:
			var gear_speeds := [0.0, 52.0, 96.0, 144.0, 192.0, 245.0, 325.0]
			if current_gear < 6 and speed_kmh > gear_speeds[current_gear]:
				current_gear += 1
			elif current_gear > 1 and speed_kmh < gear_speeds[current_gear - 1] - 12.0:
				current_gear -= 1

	var gear_torque_scale := 1.0
	if current_gear == -1:
		gear_torque_scale = -0.75
	elif current_gear > 0:
		gear_torque_scale = clampf(1.38 - (current_gear - 1) * 0.14, 0.55, 1.38)

	var fwd_speed := linear_velocity.dot(global_transform.basis.z)
	if current_gear == -1:
		engine_force = reverse_brake * base_engine_force * gear_torque_scale
		brake = throttle * base_brake_force
	else:
		engine_force = throttle * base_engine_force * gear_torque_scale
		if reverse_brake > 0.05 and fwd_speed > 1.2:
			brake = reverse_brake * base_brake_force
		elif reverse_brake > 0.05 and fwd_speed <= 1.2:
			engine_force = -reverse_brake * base_engine_force * 0.65
			brake = 0.0
		else:
			brake = 0.0

	# Bright brake lights when braking or handbraking
	_taillight_mat.emission_energy_multiplier = 7.5 if (brake > 0.5 or handbrake) else 2.6

	# Handbrake & dynamic weather grip on rear wheels for drifting
	for w in _wheels:
		if handbrake and not w.use_as_steering:
			w.wheel_friction_slip = base_friction_slip * weather_grip * 0.30
			brake = maxf(brake, 8.0)
		else:
			w.wheel_friction_slip = base_friction_slip * weather_grip

	# Simulated RPM for tachometer
	var gear_top := maxf(35.0, float(abs(current_gear)) * 48.0)
	var target_rpm := clampf(950.0 + (speed_kmh / gear_top) * (max_rpm - 1100.0) + throttle * 950.0, 900.0, max_rpm)
	current_rpm = lerpf(current_rpm, target_rpm, delta * 8.0)

	# Smooth camera auto-centering behind vehicle when moving
	if speed_kmh > 8.0 and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		_cam_yaw = lerpf(_cam_yaw, 0.0, delta * 1.4)
	_cam_pivot.rotation = Vector3(_cam_pitch, _cam_yaw, 0.0)

	_update_drift_scoring(delta)


func _update_drift_scoring(delta: float) -> void:
	if speed_kmh > 26.0:
		var vel_flat := Vector3(linear_velocity.x, 0.0, linear_velocity.z).normalized()
		var fwd_flat := Vector3(global_transform.basis.z.x, 0.0, global_transform.basis.z.z).normalized()
		var slip_deg := rad_to_deg(acos(clampf(vel_flat.dot(fwd_flat), -1.0, 1.0)))
		if slip_deg >= 15.0 and slip_deg <= 78.0:
			_drift_grace = 1.2
			drift_combo += (speed_kmh * 1.6) * (slip_deg / 28.0) * delta
			drift_score_changed.emit(drift_combo, drift_total)
			return

	if drift_combo > 0.0:
		_drift_grace -= delta
		if _drift_grace <= 0.0:
			var banked := int(drift_combo)
			drift_total += banked
			if banked >= 200:
				SaveManager.add_currency(int(banked * 0.5))
			drift_combo = 0.0
			drift_score_changed.emit(drift_combo, drift_total)


func _on_body_collision(_other: Node) -> void:
	if speed_kmh > 45.0:
		health = maxf(10.0, health - (speed_kmh - 40.0) * 0.12)


func _add_aero_blade(parent: Node3D, sz: Vector3, pos: Vector3, mat: Material, node_name: String) -> MeshInstance3D:
	var mi := MeshInstance3D.new()
	mi.name = node_name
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
