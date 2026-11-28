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

float vhsHash(vec2 p)
{
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

void main()
{
    vec3 N = normalize(v_normal);
    vec3 V = normalize(u_camera_position - v_world_position);

    vec3 to_light = u_light_position - v_world_position;
    float dist = length(to_light);
    vec3 L = to_light / max(dist, 0.0001);

    float d = clamp(dist / max(u_light_radius, 0.001), 0.0, 1.0);
    float attenuation = u_light_intensity * pow(1.0 - d * d, 1.45);
    float NdotL = max(0.0, dot(N, L));

    // 1. Distorsión horizontal tipo cinta VHS (bandas de tracking y jitter)
    float line_y = floor(gl_FragCoord.y * 0.5);
    float tape_jitter = (vhsHash(vec2(line_y, floor(u_light_position.x * 12.0))) - 0.5) * 0.012;
    float tracking_band = smoothstep(0.92, 0.99, sin(gl_FragCoord.y * 0.035 + u_light_position.y * 4.0));

    // 2. Sangrado cromático VHS (muestreo desplazado entre canales R y B)
    vec2 uv_r = v_uv + vec2(0.004 + tape_jitter + tracking_band * 0.015, 0.0);
    vec2 uv_g = v_uv + vec2(tape_jitter, 0.0);
    vec2 uv_b = v_uv - vec2(0.004 - tape_jitter, 0.0);

    float r = texture2D(u_texture, uv_r).r;
    float g = texture2D(u_texture, uv_g).g;
    float b = texture2D(u_texture, uv_b).b;
    float a = texture2D(u_texture, v_uv).a;

    vec3 tex_rgb = vec3(r, g, b);
    float max_c = max(tex_rgb.r, max(tex_rgb.g, tex_rgb.b));
    float min_c = min(tex_rgb.r, min(tex_rgb.g, tex_rgb.b));
    if (max_c > 0.85 && (max_c - min_c) < 0.08) {
        tex_rgb *= u_color.rgb;
    }

    // 3. Iluminación cruda de flash/foco de videocámara con sombras empastadas
    float light_val = 0.16 + NdotL * attenuation * 1.15;
    vec3 vhs_lit = tex_rgb * light_val * mix(vec3(0.92, 0.96, 1.05), u_light_color, 0.30);

    // Desaturación parcial y contraste lavado en negros (típico de cinta magnética)
    float luma = dot(vhs_lit, vec3(0.299, 0.587, 0.114));
    vec3 tape_color = mix(vec3(luma), vhs_lit, 0.72);
    tape_color = smoothstep(0.02, 0.88, tape_color) * 0.92 + vec3(0.03, 0.03, 0.05);

    // Líneas de ruido blanco en la banda de tracking
    float static_snow = vhsHash(gl_FragCoord.xy + u_light_position.xy) * tracking_band * 0.35;
    float scanline = 0.90 + 0.10 * sin(gl_FragCoord.y * 3.14159);
    vec3 final_color = tape_color * scanline + vec3(static_snow);

    // 4. Resaltado HackeableObject (u_Kd) - Interferencia cian/rojo de señal
    float NdotV = max(0.0, dot(N, V));
    vec3 kd_excess = max(u_Kd - vec3(1.0), vec3(0.0));
    if (length(kd_excess) > 0.001) {
        float rim = step(NdotV, 0.34);
        vec3 glitch_col = vec3(0.15, 0.95, 1.0);
        final_color = mix(final_color, glitch_col, rim > 0.5 ? 0.92 : 0.38);
    }

    gl_FragColor = vec4(clamp(final_color, 0.0, 1.0), a * u_color.a);
}