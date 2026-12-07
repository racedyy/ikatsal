shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, specular_schlick_ggx;

uniform vec3 deep_color : source_color = vec3(0.02, 0.14, 0.26);
uniform vec3 shallow_color : source_color = vec3(0.06, 0.36, 0.44);
uniform float wave_speed = 0.65;
uniform float wave_scale = 0.18;

float hash21(vec2 p) {
	p = fract(p * vec2(123.34, 456.21));
	p += dot(p, p + 45.32);
	return fract(p.x * p.y);
}

float noise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	float a = hash21(i);
	float b = hash21(i + vec2(1.0, 0.0));
	float c = hash21(i + vec2(0.0, 1.0));
	float d = hash21(i + vec2(1.0, 1.0));
	return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

void vertex() {
	vec3 wp = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float t = TIME * wave_speed;
	float h = sin(wp.x * 0.22 + t * 1.4) * 0.14 + cos(wp.z * 0.17 - t * 1.1) * 0.12;
	VERTEX.y += h;
}

void fragment() {
	vec3 wp = (INV_VIEW_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float t = TIME * wave_speed;
	vec2 uv1 = wp.xz * wave_scale + vec2(t * 0.22, t * 0.14);
	vec2 uv2 = wp.xz * (wave_scale * 2.1) - vec2(t * 0.18, -t * 0.25);

	float n1 = noise(uv1 * 3.0);
	float n2 = noise(uv2 * 4.0);
	float nx = (noise((uv1 + vec2(0.08, 0.0)) * 3.0) - n1) * 1.8 + (noise((uv2 + vec2(0.06, 0.0)) * 4.0) - n2) * 1.2;
	float nz = (noise((uv1 + vec2(0.0, 0.08)) * 3.0) - n1) * 1.8 + (noise((uv2 + vec2(0.0, 0.06)) * 4.0) - n2) * 1.2;

	NORMAL = normalize(NORMAL + vec3(nx, 0.0, nz) * 0.45);

	float fresnel = pow(1.0 - clamp(dot(normalize(NORMAL), normalize(VIEW)), 0.0, 1.0), 4.0);
	float coast_factor = clamp((wp.x - 150.0) / 85.0, 0.0, 1.0);
	vec3 base_col = mix(shallow_color, deep_color, coast_factor);
	vec3 sky_tint = vec3(0.52, 0.70, 0.86);

	ALBEDO = mix(base_col, sky_tint, fresnel * 0.55);
	ROUGHNESS = mix(0.04, 0.14, n2);
	METALLIC = 0.25;
	SPECULAR = 0.85;
}
