varying vec3 v_position;
varying vec3 v_world_position;
varying vec3 v_normal;
varying vec2 v_uv;
varying vec4 v_color;

uniform sampler2D u_texture;
uniform vec4 u_color;
uniform vec3 u_Kd;
uniform vec3 u_light_position;
uniform vec3 u_light_color;
uniform float u_light_intensity;
uniform float u_light_radius;
uniform vec3 u_camera_position;

void main()
{
    vec3 N = normalize(v_normal);
    vec3 V = normalize(u_camera_position - v_world_position);

    vec3 to_light = u_light_position - v_world_position;
    float dist = length(to_light);
    vec3 L = to_light / max(dist, 0.0001);
    vec3 H = normalize(L + V);

    // 1. Iluminación neón de alto contraste con reflejos cromados
    float d = clamp(dist / max(u_light_radius, 0.001), 0.0, 1.0);
    float attenuation = u_light_intensity * pow(1.0 - d * d, 1.25);

    float NdotL = max(0.0, dot(N, L));
    float NdotH = max(0.0, dot(N, H));
    float chrome_spec = pow(NdotH, 24.0) * 0.85;

    vec4 tex_color = texture2D(u_texture, v_uv);
    float max_c = max(tex_color.r, max(tex_color.g, tex_color.b));
    float min_c = min(tex_color.r, min(tex_color.g, tex_color.b));
    if (max_c > 0.85 && (max_c - min_c) < 0.08) {
        tex_color.rgb *= u_color.rgb;
    }

    float luma = dot(tex_color.rgb, vec3(0.299, 0.587, 0.114));

    // 2. Paleta Outrun: sombras púrpura eléctrico vs. luces magenta/naranja atardecer
    vec3 shadow_purple = vec3(0.11, 0.04, 0.24);
    vec3 mid_magenta   = vec3(0.88, 0.16, 0.58);
    vec3 sunset_gold   = vec3(1.00, 0.68, 0.22);
    vec3 neon_cyan     = vec3(0.08, 0.92, 0.98);

    float light_energy = clamp(NdotL * attenuation * (0.45 + luma * 0.85), 0.0, 1.0);
    vec3 outrun_grad = mix(shadow_purple, mid_magenta, smoothstep(0.05, 0.55, light_energy));
    outrun_grad = mix(outrun_grad, sunset_gold, smoothstep(0.55, 0.95, light_energy));

    // 3. Rim light cian neón intenso en todas las siluetas
    float NdotV = max(0.0, dot(N, V));
    float neon_rim = pow(1.0 - NdotV, 2.6);

    // 4. Líneas de rejilla láser sutiles sobre el suelo (planos horizontales)
    float is_floor = step(0.85, N.y);
    vec2 grid_uv = abs(fract(v_world_position.xz * 1.2 - 0.5) - 0.5);
    float laser_line = 1.0 - smoothstep(0.02, 0.05, min(grid_uv.x, grid_uv.y));
    float floor_grid = is_floor * laser_line * 0.35;

    vec3 final_color = outrun_grad + neon_cyan * (neon_rim * 0.85 + floor_grid) + vec3(1.0, 0.90, 0.95) * chrome_spec;

    // 5. Resaltado HackeableObject (u_Kd) - Destello blanco/amarillo arcade
    vec3 kd_excess = max(u_Kd - vec3(1.0), vec3(0.0));
    if (length(kd_excess) > 0.001) {
        final_color = mix(final_color, vec3(1.0, 0.98, 0.35), neon_rim > 0.35 ? 0.95 : 0.45);
    }

    gl_FragColor = vec4(clamp(final_color, 0.0, 1.0), tex_color.a * u_color.a);
}