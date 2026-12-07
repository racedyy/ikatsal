shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, specular_schlick_ggx;

uniform vec3 frame_color : source_color = vec3(0.18, 0.20, 0.24);
uniform vec3 glass_tint : source_color = vec3(0.09, 0.17, 0.24);
uniform float night_glow : hint_range(0.0, 2.0) = 0.25;

varying vec3 world_pos;

float hash21(vec2 p) {
	p = fract(p * vec2(234.34, 435.345));
	p += dot(p, p + 34.23);
	return fract(p.x * p.y);
}

void vertex() {
	world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	// Architectural floor & window bay grid (3.6m floor height, 2.2m window bay)
	float horiz = abs(NORMAL.x) > 0.5 ? world_pos.z : world_pos.x;
	vec2 cell_id = floor(vec2(horiz / 2.2, world_pos.y / 3.6));
	vec2 cell_uv = fract(vec2(horiz / 2.2, world_pos.y / 3.6));

	bool is_mullion = (cell_uv.x < 0.09 || cell_uv.x > 0.91 || cell_uv.y < 0.18 || cell_uv.y > 0.94);

	if (is_mullion) {
		ALBEDO = frame_color;
		ROUGHNESS = 0.62;
		METALLIC = 0.25;
		EMISSION = vec3(0.0);
	} else {
		float room_rand = hash21(cell_id);
		float room_lit = step(0.55, room_rand);
		vec3 interior_col = mix(vec3(0.06, 0.08, 0.11), vec3(0.85, 0.74, 0.55), room_lit * 0.45);
		ALBEDO = mix(glass_tint, interior_col, 0.45);
		ROUGHNESS = 0.05;
		METALLIC = 0.88;
		SPECULAR = 0.9;
		EMISSION = vec3(1.0, 0.86, 0.62) * room_lit * night_glow * (0.4 + 0.6 * cell_uv.y);
	}
}
