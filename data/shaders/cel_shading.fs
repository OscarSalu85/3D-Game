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

float hash12(vec2 p)
{
    vec3 p3  = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void main()
{
    vec3 N = normalize(v_normal);
    vec3 V = normalize(u_camera_position - v_world_position);

    vec3 to_light = u_light_position - v_world_position;
    float dist = length(to_light);
    vec3 L = to_light / max(dist, 0.0001);
    vec3 H = normalize(L + V);

    // 1. Night Gain CCTV lighting
    float d = clamp(dist / max(u_light_radius, 0.001), 0.0, 1.0);
    float attenuation = u_light_intensity * pow(1.0 - d * d, 1.35);

    float NdotL = max(0.0, dot(N, L));
    float NdotH = max(0.0, dot(N, H));
    float spec = pow(NdotH, 24.0) * 0.32;

    float light_val = 0.30 + (NdotL + spec) * attenuation * 1.0;

    // 2. Base texture & original color preservation
    vec4 tex_color = texture2D(u_texture, v_uv);
    float max_c = max(tex_color.r, max(tex_color.g, tex_color.b));
    float min_c = min(tex_color.r, min(tex_color.g, tex_color.b));
    if (max_c > 0.85 && (max_c - min_c) < 0.08) {
        tex_color.rgb *= u_color.rgb;
    }

    float luma = dot(tex_color.rgb, vec3(0.299, 0.587, 0.114));
    float NdotV = max(0.0, dot(N, V));
    float ir_rim = pow(1.0 - NdotV, 2.8) * 0.38;
    float edge_sharp = smoothstep(0.42, 0.85, length(fwidth(N))) * 0.25;

    // 3. CRT signal, scanlines & grain
    float signal = clamp(luma * light_val * 1.25 + ir_rim + edge_sharp, 0.03, 1.0);
    signal = smoothstep(0.04, 0.90, signal);

    // Banda clara ancha y franjas oscuras un poco más oscuras
    float wave = 0.5 + 0.5 * sin(gl_FragCoord.y * 1.55);
    float bright_band = pow(wave, 0.36);
    float dark_line = smoothstep(0.0, 0.40, wave);
    float scanline = mix(0.78, 1.12, bright_band) * mix(0.54, 1.0, dark_line);

    float grain = (hash12(gl_FragCoord.xy + fract(u_light_position.xy) * 100.0) - 0.5) * 0.06;
    float crt_luma = clamp(signal * scanline + grain, 0.0, 1.0);

    // 4. Tactical Green Phosphor layer
    vec3 shadow_tint = vec3(0.015, 0.06, 0.04);
    vec3 phosphor_green = vec3(0.18, 0.98, 0.48);
    vec3 green_crt = mix(shadow_tint, phosphor_green, crt_luma);
    green_crt += vec3(0.35, 0.45, 0.40) * smoothstep(0.76, 1.0, crt_luma);

    // 5. Original Color layer (shaded with the same CRT scanlines & edge boost)
    vec3 og_shaded = tex_color.rgb * light_val * mix(vec3(0.95, 1.0, 0.98), u_light_color, 0.25);
    og_shaded += phosphor_green * (ir_rim * 0.45 + edge_sharp * 0.40);
    og_shaded = clamp(og_shaded * scanline + vec3(grain), 0.0, 1.0);

    // 6. Blend between Tactical Green (0.0) and Original Color (1.0)
    float og_color_mix = 0.45; // Adjust between 0.25 (subtle tint) and 0.70 (rich color)
    vec3 final_color = mix(green_crt, og_shaded, og_color_mix);

    // 7. HackeableObject highlight (u_Kd)
    vec3 kd_excess = max(u_Kd - vec3(1.0), vec3(0.0));
    if (length(kd_excess) > 0.001) {
        float hover_edge = step(NdotV, 0.34);
        vec3 hud_select = vec3(0.95, 1.0, 0.45);
        final_color = mix(final_color, hud_select, hover_edge > 0.5 ? 0.92 : 0.38);
    }

    gl_FragColor = vec4(clamp(final_color, 0.0, 1.0), tex_color.a * u_color.a);
}
