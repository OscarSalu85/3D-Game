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

// Ruido analógico pseudoaleatorio por píxel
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

    // 1. Iluminación estilo cámara de vigilancia (con ganancia automática en sombras)
    float d = clamp(dist / max(u_light_radius, 0.001), 0.0, 1.0);
    float attenuation = u_light_intensity * pow(1.0 - d * d, 1.35);

    float NdotL = max(0.0, dot(N, L));
    float NdotH = max(0.0, dot(N, H));
    float spec = pow(NdotH, 24.0) * 0.30;

    // Luz ambiental alta tipo "Night Gain" de cámara CCTV para que todo sea legible
    float light_val = 0.32 + (NdotL + spec) * attenuation * 0.95;

    // 2. Textura base y contraste de señal de vídeo
    vec4 tex_color = texture2D(u_texture, v_uv);
    float max_c = max(tex_color.r, max(tex_color.g, tex_color.b));
    float min_c = min(tex_color.r, min(tex_color.g, tex_color.b));
    if (max_c > 0.85 && (max_c - min_c) < 0.08) {
        tex_color.rgb *= u_color.rgb;
    }

    float luma = dot(tex_color.rgb, vec3(0.299, 0.587, 0.114));
    // Realce de silueta sutil (halo de cámara infrarroja)
    float NdotV = max(0.0, dot(N, V));
    float ir_rim = pow(1.0 - NdotV, 3.0) * 0.35;

    float signal = clamp(luma * light_val * 1.25 + ir_rim, 0.04, 1.0);
    // Curva de contraste de tubo CRT
    signal = smoothstep(0.03, 0.92, signal);

    // 3. Scanlines horizontales CRT y grano analógico
    float scanline = 0.86 + 0.14 * sin(gl_FragCoord.y * 2.2);
    float grain = (hash12(gl_FragCoord.xy + fract(u_light_position.xy) * 100.0) - 0.5) * 0.07;

    float crt_luma = clamp(signal * scanline + grain, 0.0, 1.0);

    // 4. Paleta de monitor CCTV: Verde fósforo P31 (cambia a Ámbar si prefieres)
    vec3 shadow_tint = vec3(0.02, 0.07, 0.05);
    vec3 phosphor_green = vec3(0.22, 0.96, 0.52);
    // Opción alternativa Ámbar industrial: vec3(1.00, 0.68, 0.18)

    vec3 final_color = mix(shadow_tint, phosphor_green, crt_luma);
    // Picos de luz (camisa del objetivo, reflejos) tiran hacia blanco fósforo brillante
    final_color += vec3(0.35, 0.45, 0.40) * smoothstep(0.78, 1.0, crt_luma);

    // 5. Resaltado al seleccionar un HackeableObject (u_Kd) - Marco/pulso blanco-cian
    vec3 kd_excess = max(u_Kd - vec3(1.0), vec3(0.0));
    float is_hovered = clamp(length(kd_excess), 0.0, 1.0);
    if (is_hovered > 0.001) {
        float hover_edge = step(NdotV, 0.34);
        vec3 hud_select = vec3(0.85, 1.0, 0.98);
        final_color = mix(final_color, hud_select, hover_edge > 0.5 ? 0.90 : 0.35);
    }

    gl_FragColor = vec4(final_color, tex_color.a * u_color.a);
}