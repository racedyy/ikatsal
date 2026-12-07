extends Node

enum WeatherState { CLEAR, OVERCAST, RAIN, FOG, STORM }

signal weather_changed(state: int, wetness: float)

var time_of_day: float = 10.5 # 0..24h
var time_speed_hours_per_sec: float = 0.012 # ~33 real minutes = 24h game day
var pause_time: bool = false

var current_weather: int = WeatherState.CLEAR
var road_wetness: float = 0.0
var target_wetness: float = 0.0
var fog_density: float = 0.0012
var target_fog_density: float = 0.0012
var wind_strength: float = 0.2
var target_wind_strength: float = 0.2

var _sun_light: DirectionalLight3D
var _world_env: WorldEnvironment
var _road_materials: Array[StandardMaterial3D] = []
var _rain_particles: GPUParticles3D


func _ready() -> void:
	time_of_day = float(SaveManager.data.get("time_of_day", 10.5))


func bind_scene_environment(sun: DirectionalLight3D, env: WorldEnvironment, road_mats: Array[StandardMaterial3D], rain_node: GPUParticles3D = null) -> void:
	_sun_light = sun
	_world_env = env
	_road_materials = road_mats
	_rain_particles = rain_node
	_apply_environment(1.0)


func cycle_weather() -> void:
	set_weather((current_weather + 1) % 5)


func set_weather(state: int) -> void:
	current_weather = state
	match current_weather:
		WeatherState.CLEAR:
			target_wetness = 0.0
			target_fog_density = 0.0008
			target_wind_strength = 0.2
		WeatherState.OVERCAST:
			target_wetness = 0.1
			target_fog_density = 0.0022
			target_wind_strength = 0.4
		WeatherState.RAIN:
			target_wetness = 0.85
			target_fog_density = 0.0045
			target_wind_strength = 0.65
		WeatherState.FOG:
			target_wetness = 0.25
			target_fog_density = 0.014
			target_wind_strength = 0.15
		WeatherState.STORM:
			target_wetness = 1.0
			target_fog_density = 0.007
			target_wind_strength = 1.0
	weather_changed.emit(current_weather, target_wetness)


func get_weather_label() -> String:
	match current_weather:
		WeatherState.CLEAR: return "Ensoleille"
		WeatherState.OVERCAST: return "Nuageux"
		WeatherState.RAIN: return "Pluie"
		WeatherState.FOG: return "Brouillard"
		WeatherState.STORM: return "Orage"
	return "Ensoleille"


func get_tire_grip_multiplier() -> float:
	return lerpf(1.0, 0.64, road_wetness)


func _process(delta: float) -> void:
	if not pause_time:
		time_of_day = fmod(time_of_day + time_speed_hours_per_sec * delta, 24.0)

	road_wetness = move_toward(road_wetness, target_wetness, delta * 0.25)
	fog_density = lerpf(fog_density, target_fog_density, delta * 1.5)
	wind_strength = lerpf(wind_strength, target_wind_strength, delta * 1.5)
	_apply_environment(delta)


func _apply_environment(_delta: float) -> void:
	if _sun_light != null:
		# 6:00 sunrise, 12:00 high sun, 18:00 sunset
		var sun_angle_deg := ((time_of_day - 6.0) / 24.0) * 360.0
		_sun_light.rotation_degrees = Vector3(-sun_angle_deg, -35.0, 0.0)
		var daylight := clampf(sin(deg_to_rad(sun_angle_deg)), 0.0, 1.0)
		var weather_dim := 1.0 if current_weather == WeatherState.CLEAR else (0.55 if current_weather == WeatherState.STORM else 0.72)
		_sun_light.light_energy = lerpf(0.08, 2.0, daylight) * weather_dim
		_sun_light.light_color = Color(1.0, 0.65, 0.42).lerp(Color(1.0, 0.97, 0.92), clampf(daylight * 2.2, 0.0, 1.0))

	if _world_env != null and _world_env.environment != null:
		var env := _world_env.environment
		env.fog_enabled = true
		env.fog_density = fog_density
		var daylight_env := clampf(sin(deg_to_rad(((time_of_day - 6.0) / 24.0) * 360.0)), 0.0, 1.0)
		env.ambient_light_energy = lerpf(0.25, 0.75, daylight_env)

	for mat in _road_materials:
		if mat != null:
			mat.roughness = lerpf(0.78, 0.12, road_wetness)
			mat.metallic = lerpf(0.02, 0.25, road_wetness)
			mat.clearcoat_enabled = road_wetness > 0.15
			mat.clearcoat = road_wetness * 0.9

	if _rain_particles != null:
		_rain_particles.emitting = (current_weather == WeatherState.RAIN or current_weather == WeatherState.STORM)
