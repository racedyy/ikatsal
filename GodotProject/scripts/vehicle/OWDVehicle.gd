class_name OWDVehicle
extends VehicleBody3D

## Realistic Godot 4 VehicleBody3D with:
## - Auto / Manual 6-speed gearbox, handbrake drift physics, weather grip scaling
## - Interactive doors & trunk with smooth hinge animation
## - 4 cameras (Exterior Chase, Close, Interior Cockpit, Hood)
## - Real-time 3D Garage customization (paint finishes, body kits, spoilers, rims, neons, tint, ride height, performance)

signal exit_requested()
signal drift_score_changed(combo: float, total: float)

enum CameraMode { EXTERIOR_CHASE, EXTERIOR_CLOSE, INTERIOR_COCKPIT, HOOD_CAM }

var is_player_driving: bool = false
var engine_running: bool = false
var manual_transmission: bool = false
var current_gear: int = 1
var current_rpm: float = 950.0
var max_rpm: float = 8400.0
var speed_kmh: float = 0.0
var health: float = 100.0
var camera_mode: int = CameraMode.EXTERIOR_CHASE

var door_left_open: bool = false
var trunk_open: bool = false
var _door_left_angle: float = 0.0
var _trunk_angle: float = 0.0

var drift_combo: float = 0.0
var drift_total: float = 0.0
var _drift_grace: float = 0.0

var base_engine_force: float = 420.0
var base_brake_force: float = 18.0
var base_max_steer: float = 0.48
var base_friction_slip: float = 3.1

var _wheels: Array[VehicleWheel3D] = []
var _body_paint_mat: StandardMaterial3D
var _accent_mat: StandardMaterial3D
var _glass_mat: StandardMaterial3D
var _rim_mat: StandardMaterial3D
var _neon_lights: Array[OmniLight3D] = []

var _door_left_hinge: Node3D
var _trunk_hinge: Node3D
var _spoiler_root: Node3D
var _bumper_root: Node3D
var _skirts_root: Node3D
var _steering_wheel: Node3D
var _seat_driver_marker: Marker3D
var _entry_driver_marker: Marker3D

var _cam_pivot: Node3D
var _chase_cam: Camera3D
var _cockpit_cam: Camera3D
var _hood_cam: Camera3D
var _cam_yaw: float = 0.0
var _cam_pitch: float = -0.22


func _ready() -> void:
	mass = 1380.0
	center_of_mass_mode = RigidBody3D.CENTER_OF_MASS_MODE_CUSTOM
	center_of_mass = Vector3(0.0, -0.35, 0.0)
	contact_monitor = true
	max_contacts_reported = 4
	body_entered.connect(_on_body_collision)

	_build_vehicle_geometry()
	_build_wheels()
	_build_cameras()
	apply_customization(SaveManager.data["vehicle"])


func _build_vehicle_geometry() -> void:
	# Main collision shape
	var col := CollisionShape3D.new()
	var box := BoxShape3D.new()
	box.size = Vector3(1.96, 0.92, 4.45)
	col.shape = box
	col.position = Vector3(0.0, 0.62, 0.0)
	add_child(col)

	_body_paint_mat = StandardMaterial3D.new()
	_body_paint_mat.albedo_color = Color("#d91616")
	_body_paint_mat.metallic = 0.82
	_body_paint_mat.roughness = 0.18
	_body_paint_mat.clearcoat_enabled = true
	_body_paint_mat.clearcoat = 1.0

	_accent_mat = StandardMaterial3D.new()
	_accent_mat.albedo_color = Color("#16181d")
	_accent_mat.metallic = 0.35
	_accent_mat.roughness = 0.35

	_glass_mat = StandardMaterial3D.new()
	_glass_mat.albedo_color = Color(0.06, 0.09, 0.12, 0.52)
	_glass_mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	_glass_mat.roughness = 0.05
	_glass_mat.metallic = 0.25

	_rim_mat = StandardMaterial3D.new()
	_rim_mat.albedo_color = Color("#c8cdd6")
	_rim_mat.metallic = 0.92
	_rim_mat.roughness = 0.18

	# Lower chassis body
	_add_box_mesh(self, Vector3(1.94, 0.56, 4.40), Vector3(0.0, 0.52, 0.0), _body_paint_mat, "ChassisLower")
	# Sculpted hood slope
	var hood := _add_box_mesh(self, Vector3(1.78, 0.14, 1.45), Vector3(0.0, 0.82, 1.32), _body_paint_mat, "Hood")
	hood.rotation_degrees.x = 7.0
	# Cabin roof
	_add_box_mesh(self, Vector3(1.52, 0.10, 1.55), Vector3(0.0, 1.24, -0.15), _body_paint_mat, "Roof")
	# Front & Rear windshields
	var front_glass := _add_box_mesh(self, Vector3(1.50, 0.48, 0.06), Vector3(0.0, 1.04, 0.68), _glass_mat, "Windshield")
	front_glass.rotation_degrees.x = -56.0
	var rear_glass := _add_box_mesh(self, Vector3(1.48, 0.44, 0.06), Vector3(0.0, 1.04, -0.96), _glass_mat, "RearGlass")
	rear_glass.rotation_degrees.x = 58.0

	# Interior dashboard, seats, and animated steering wheel
	_add_box_mesh(self, Vector3(1.52, 0.26, 0.42), Vector3(0.0, 0.84, 0.55), _accent_mat, "Dashboard")
	_add_box_mesh(self, Vector3(0.52, 0.62, 0.48), Vector3(-0.42, 0.72, -0.22), _accent_mat, "DriverSeat")
	_add_box_mesh(self, Vector3(0.52, 0.62, 0.48), Vector3(0.42, 0.72, -0.22), _accent_mat, "PassengerSeat")

	_steering_wheel = Node3D.new()
	_steering_wheel.position = Vector3(-0.42, 0.92, 0.32)
	_steering_wheel.rotation_degrees.x = -22.0
	add_child(_steering_wheel)
	var wheel_torus := MeshInstance3D.new()
	var torus := TorusMesh.new()
	torus.inner_radius = 0.13
	torus.outer_radius = 0.17
	wheel_torus.mesh = torus
	wheel_torus.rotation_degrees.x = 90.0
	wheel_torus.material_override = _accent_mat
	_steering_wheel.add_child(wheel_torus)

	# Headlights & Taillights
	var headlight_mat := StandardMaterial3D.new()
	headlight_mat.albedo_color = Color(1.0, 0.98, 0.9)
	headlight_mat.emission_enabled = true
	headlight_mat.emission = Color(1.0, 0.96, 0.82)
	headlight_mat.emission_energy_multiplier = 4.0
	_add_box_mesh(self, Vector3(0.36, 0.11, 0.08), Vector3(-0.68, 0.64, 2.21), headlight_mat, "HeadlightL")
	_add_box_mesh(self, Vector3(0.36, 0.11, 0.08), Vector3(0.68, 0.64, 2.21), headlight_mat, "HeadlightR")

	var taillight_mat := StandardMaterial3D.new()
	taillight_mat.albedo_color = Color(0.95, 0.06, 0.06)
	taillight_mat.emission_enabled = true
	taillight_mat.emission = Color(1.0, 0.08, 0.05)
	taillight_mat.emission_energy_multiplier = 3.5
	_add_box_mesh(self, Vector3(0.48, 0.10, 0.08), Vector3(-0.62, 0.68, -2.21), taillight_mat, "TaillightL")
	_add_box_mesh(self, Vector3(0.48, 0.10, 0.08), Vector3(0.62, 0.68, -2.21), taillight_mat, "TaillightR")

	# Interactive Left Driver Door (hinged at front pillar)
	_door_left_hinge = Node3D.new()
	_door_left_hinge.position = Vector3(-0.97, 0.56, 0.62)
	add_child(_door_left_hinge)
	_add_box_mesh(_door_left_hinge, Vector3(0.08, 0.50, 1.18), Vector3(0.0, 0.0, -0.58), _body_paint_mat, "DoorLeft")
	_add_box_mesh(_door_left_hinge, Vector3(0.05, 0.34, 0.96), Vector3(0.04, 0.40, -0.56), _glass_mat, "DoorLeftWindow")

	# Interactive Trunk (hinged at rear roofline)
	_trunk_hinge = Node3D.new()
	_trunk_hinge.position = Vector3(0.0, 0.84, -1.20)
	add_child(_trunk_hinge)
	_add_box_mesh(_trunk_hinge, Vector3(1.66, 0.10, 0.92), Vector3(0.0, 0.0, -0.48), _body_paint_mat, "TrunkLid")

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
	for offset in [Vector3(0.0, 0.18, 1.3), Vector3(0.0, 0.18, -1.3), Vector3(-0.85, 0.18, 0.0), Vector3(0.85, 0.18, 0.0)]:
		var light := OmniLight3D.new()
		light.position = offset
		light.omni_range = 3.2
		light.light_energy = 2.8
		light.visible = false
		add_child(light)
		_neon_lights.append(light)

	# Seat & Entry markers for seamless character enter/exit
	_seat_driver_marker = Marker3D.new()
	_seat_driver_marker.position = Vector3(-0.42, 0.56, -0.08)
	add_child(_seat_driver_marker)

	_entry_driver_marker = Marker3D.new()
	_entry_driver_marker.position = Vector3(-1.55, 0.15, 0.05)
	add_child(_entry_driver_marker)


func _build_wheels() -> void:
	var tire_mat := StandardMaterial3D.new()
	tire_mat.albedo_color = Color(0.09, 0.09, 0.10)
	tire_mat.roughness = 0.85

	var wheel_specs := [
		{"name": "WheelFL", "pos": Vector3(-0.92, 0.36, 1.38), "steer": true, "traction": false},
		{"name": "WheelFR", "pos": Vector3(0.92, 0.36, 1.38), "steer": true, "traction": false},
		{"name": "WheelRL", "pos": Vector3(-0.92, 0.36, -1.38), "steer": false, "traction": true},
		{"name": "WheelRR", "pos": Vector3(0.92, 0.36, -1.38), "steer": false, "traction": true},
	]

	for spec in wheel_specs:
		var w := VehicleWheel3D.new()
		w.name = spec["name"]
		w.position = spec["pos"]
		w.use_as_steering = spec["steer"]
		w.use_as_traction = spec["traction"]
		w.wheel_radius = 0.36
		w.wheel_rest_length = 0.16
		w.wheel_friction_slip = base_friction_slip
		w.suspension_travel = 0.20
		w.suspension_stiffness = 46.0
		w.damping_compression = 3.2
		w.damping_relaxation = 3.8

		var tire_mesh := MeshInstance3D.new()
		var cyl := CylinderMesh.new()
		cyl.top_radius = 0.36
		cyl.bottom_radius = 0.36
		cyl.height = 0.28
		tire_mesh.mesh = cyl
		tire_mesh.rotation_degrees.z = 90.0
		tire_mesh.material_override = tire_mat
		w.add_child(tire_mesh)

		var rim_mesh := MeshInstance3D.new()
		var rim_cyl := CylinderMesh.new()
		rim_cyl.top_radius = 0.24
		rim_cyl.bottom_radius = 0.24
		rim_cyl.height = 0.295
		rim_mesh.mesh = rim_cyl
		rim_mesh.rotation_degrees.z = 90.0
		rim_mesh.material_override = _rim_mat
		w.add_child(rim_mesh)

		add_child(w)
		_wheels.append(w)


func _build_cameras() -> void:
	_cam_pivot = Node3D.new()
	_cam_pivot.position = Vector3(0.0, 1.45, 0.0)
	add_child(_cam_pivot)

	_chase_cam = Camera3D.new()
	_chase_cam.position = Vector3(0.0, 1.35, -5.6)
	_chase_cam.rotation_degrees = Vector3(-11.0, 180.0, 0.0)
	_chase_cam.fov = 68.0
	_cam_pivot.add_child(_chase_cam)

	_cockpit_cam = Camera3D.new()
	_cockpit_cam.position = Vector3(-0.42, 1.09, -0.06)
	_cockpit_cam.rotation_degrees = Vector3(-3.0, 180.0, 0.0)
	_cockpit_cam.fov = 74.0
	add_child(_cockpit_cam)

	_hood_cam = Camera3D.new()
	_hood_cam.position = Vector3(0.0, 1.02, 0.85)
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
			_chase_cam.position = Vector3(0.0, 1.35, -5.6)
			_chase_cam.make_current()
		CameraMode.EXTERIOR_CLOSE:
			_chase_cam.position = Vector3(0.0, 1.05, -4.1)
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
	var primary := Color(str(cfg.get("primary_color", "#d91616")))
	var secondary := Color(str(cfg.get("secondary_color", "#181a1f")))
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
	_glass_mat.albedo_color = Color(0.04, 0.06, 0.09, lerpf(0.22, 0.92, tint))

	# Neon underglow
	var neon_on := bool(cfg.get("neon_enabled", false))
	var neon_col := Color(str(cfg.get("neon_color", "#00d9ff")))
	for l in _neon_lights:
		l.visible = neon_on
		l.light_color = neon_col

	# Rim style
	var rim_style := str(cfg.get("rims", "multispoke"))
	match rim_style:
		"track_gold": _rim_mat.albedo_color = Color("#d4af37")
		"deep_dish": _rim_mat.albedo_color = Color("#1b1d22")
		"multispoke": _rim_mat.albedo_color = Color("#dce2eb")
		_: _rim_mat.albedo_color = Color("#8f96a3")

	# Spoiler 3D swap
	_clear_children(_spoiler_root)
	var spoiler := str(cfg.get("spoiler", "gt_wing"))
	if spoiler == "lip":
		_add_box_mesh(_spoiler_root, Vector3(1.62, 0.06, 0.16), Vector3(0.0, 0.88, -2.12), _accent_mat, "LipSpoiler")
	elif spoiler == "gt_wing":
		_add_box_mesh(_spoiler_root, Vector3(0.08, 0.28, 0.16), Vector3(-0.52, 0.98, -2.02), _accent_mat, "WingStrutL")
		_add_box_mesh(_spoiler_root, Vector3(0.08, 0.28, 0.16), Vector3(0.52, 0.98, -2.02), _accent_mat, "WingStrutR")
		_add_box_mesh(_spoiler_root, Vector3(1.88, 0.06, 0.28), Vector3(0.0, 1.13, -2.05), _accent_mat, "WingBlade")
	elif spoiler == "drift_wing":
		_add_box_mesh(_spoiler_root, Vector3(0.08, 0.42, 0.18), Vector3(-0.62, 1.04, -2.06), _accent_mat, "DriftStrutL")
		_add_box_mesh(_spoiler_root, Vector3(0.08, 0.42, 0.18), Vector3(0.62, 1.04, -2.06), _accent_mat, "DriftStrutR")
		_add_box_mesh(_spoiler_root, Vector3(2.04, 0.07, 0.34), Vector3(0.0, 1.26, -2.10), _body_paint_mat, "DriftBlade")

	# Front Bumper 3D swap
	_clear_children(_bumper_root)
	var bumper := str(cfg.get("front_bumper", "sport"))
	if bumper == "sport":
		_add_box_mesh(_bumper_root, Vector3(1.98, 0.12, 0.22), Vector3(0.0, 0.28, 2.24), _accent_mat, "SportSplitter")
	elif bumper == "race_splitter":
		_add_box_mesh(_bumper_root, Vector3(2.08, 0.08, 0.38), Vector3(0.0, 0.24, 2.30), _accent_mat, "RaceSplitter")
		_add_box_mesh(_bumper_root, Vector3(0.06, 0.20, 0.32), Vector3(-1.02, 0.34, 2.26), _body_paint_mat, "CanardL")
		_add_box_mesh(_bumper_root, Vector3(0.06, 0.20, 0.32), Vector3(1.02, 0.34, 2.26), _body_paint_mat, "CanardR")

	# Side Skirts / Widebody
	_clear_children(_skirts_root)
	var skirts := str(cfg.get("side_skirts", "aero"))
	if skirts == "aero":
		_add_box_mesh(_skirts_root, Vector3(0.10, 0.10, 2.20), Vector3(-0.99, 0.26, 0.0), _accent_mat, "SkirtL")
		_add_box_mesh(_skirts_root, Vector3(0.10, 0.10, 2.20), Vector3(0.99, 0.26, 0.0), _accent_mat, "SkirtR")
	elif skirts == "widebody":
		_add_box_mesh(_skirts_root, Vector3(0.18, 0.24, 2.35), Vector3(-1.03, 0.34, 0.0), _body_paint_mat, "WideL")
		_add_box_mesh(_skirts_root, Vector3(0.18, 0.24, 2.35), Vector3(1.03, 0.34, 0.0), _body_paint_mat, "WideR")

	# Performance & Ride Height recalculation
	var eng_lvl := int(cfg.get("engine_level", 1))
	var turbo_lvl := int(cfg.get("turbo_level", 1))
	var brake_lvl := int(cfg.get("brakes_level", 1))
	var susp_lvl := int(cfg.get("suspension_level", 1))
	var tire_lvl := int(cfg.get("tires_level", 1))
	var ride_h := clampf(float(cfg.get("ride_height", 0.0)), -0.08, 0.08)

	base_engine_force = 400.0 + (eng_lvl - 1) * 95.0 + (turbo_lvl - 1) * 75.0
	base_brake_force = 16.0 + (brake_lvl - 1) * 4.5
	base_friction_slip = 2.9 + (tire_lvl - 1) * 0.35

	for w in _wheels:
		w.wheel_rest_length = clampf(0.16 + ride_h, 0.07, 0.25)
		w.suspension_stiffness = 44.0 + (susp_lvl - 1) * 10.0
		w.wheel_friction_slip = base_friction_slip


func _unhandled_input(event: InputEvent) -> void:
	if not is_player_driving:
		return

	if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		_cam_yaw -= event.relative.x * 0.0035
		_cam_pitch = clampf(_cam_pitch - event.relative.y * 0.003, -0.55, 0.20)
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
	# Smooth panel hinge animations
	_door_left_angle = lerpf(_door_left_angle, -68.0 if door_left_open else 0.0, delta * 7.0)
	_door_left_hinge.rotation_degrees.y = _door_left_angle
	_trunk_angle = lerpf(_trunk_angle, 58.0 if trunk_open else 0.0, delta * 6.0)
	_trunk_hinge.rotation_degrees.x = _trunk_angle

	speed_kmh = linear_velocity.length() * 3.6
	var weather_grip := TimeWeather.get_tire_grip_multiplier()

	if not is_player_driving:
		engine_force = 0.0
		steering = move_toward(steering, 0.0, delta * 3.0)
		return

	var throttle := Input.get_action_strength("move_forward")
	var reverse_brake := Input.get_action_strength("move_backward")
	var steer_input := Input.get_action_strength("move_left") - Input.get_action_strength("move_right")
	var handbrake := Input.is_action_pressed("jump_or_handbrake")

	# Speed-sensitive steering for realistic high-speed stability
	var speed_factor := clampf(1.0 - (speed_kmh / 260.0), 0.28, 1.0)
	steering = move_toward(steering, steer_input * base_max_steer * speed_factor, delta * 3.8)
	_steering_wheel.rotation_degrees.z = -steering * 260.0

	# Automatic gear selection
	if not manual_transmission:
		if reverse_brake > 0.2 and linear_velocity.dot(global_transform.basis.z) < 0.8:
			current_gear = -1
		elif current_gear <= 0 and throttle > 0.1:
			current_gear = 1
		elif current_gear > 0:
			var gear_speeds := [0.0, 48.0, 88.0, 132.0, 178.0, 228.0, 310.0]
			if current_gear < 6 and speed_kmh > gear_speeds[current_gear]:
				current_gear += 1
			elif current_gear > 1 and speed_kmh < gear_speeds[current_gear - 1] - 12.0:
				current_gear -= 1

	var gear_torque_scale := 1.0
	if current_gear == -1:
		gear_torque_scale = -0.75
	elif current_gear > 0:
		gear_torque_scale = clampf(1.35 - (current_gear - 1) * 0.14, 0.55, 1.35)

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

	# Handbrake & dynamic weather grip on rear wheels for realistic drifting
	for i in _wheels.size():
		var w := _wheels[i]
		if handbrake and not w.use_as_steering:
			w.wheel_friction_slip = base_friction_slip * weather_grip * 0.32
			brake = maxf(brake, 8.0)
		else:
			w.wheel_friction_slip = base_friction_slip * weather_grip

	# Simulated RPM for tachometer & audio
	var gear_top := maxf(35.0, float(abs(current_gear)) * 46.0)
	var target_rpm := clampf(950.0 + (speed_kmh / gear_top) * (max_rpm - 1100.0) + throttle * 900.0, 900.0, max_rpm)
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


func _add_box_mesh(parent: Node3D, sz: Vector3, pos: Vector3, mat: Material, node_name: String) -> MeshInstance3D:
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
