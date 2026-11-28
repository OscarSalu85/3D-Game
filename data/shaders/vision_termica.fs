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

// Paleta termográfica FLIR (0.0 = frío extremo -> 1.0 = calor corporal/electrónico)
vec3 thermalPalette(float t)
{
    t = clamp(t, 0.0, 1.0);
    vec3 c0 = vec3(0.04, 0.03, 0.16); // Azul noche muy frío
    vec3 c1 = vec3(0.12, 0.18, 0.65); // Azul cobalto frío
    vec3 c2 = vec3(0.55, 0.10, 0.58); // Magenta / púrpura templado
    vec3 c3 = vec3(0.95, 0.32, 0.08); // Naranja cálido
    vec3 c4 = vec3(1.00, 0.88, 0.18); // Amarillo intenso
    vec3 c5 = vec3(1.00, 0.99, 0.92); // Blanco incandescente

    if (t < 0.25) return mix(c0, c1, t / 0.25);
    if (t < 0.48) return mix(c1, c2, (t - 0.25) / 0.23);
    if (t < 0.70) return mix(c2, c3, (t - 0.48) / 0.22);
    if (t < 0.88) return mix(c3, c4, (t - 0.70) / 0.18);
    return mix(c4, c5, (t - 0.88) / 0.12);
}

void main()
{
    vec3 N = normalize(v_normal);
    vec3 V = normalize(u_camera_position - v_world_position);

    vec3 to_light = u_light_position - v_world_position;
    float dist = length(to_light);
    vec3 L = to_light / max(dist, 0.0001);

    // 1. Radiación térmica ambiental y cercana al foco de calor
    float d = clamp(dist / max(u_light_radius, 0.001), 0.0, 1.0);
    float heat_falloff = u_light_intensity * pow(1.0 - d * d, 1.5);
    float NdotL = max(0.0, dot(N, L));

    // 2. Firma térmica según el material/textura del objeto
    vec4 tex_color = texture2D(u_texture, v_uv);
    float max_c = max(tex_color.r, max(tex_color.g, tex_color.b));
    float min_c = min(tex_color.r, min(tex_color.g, tex_color.b));
    if (max_c > 0.85 && (max_c - min_c) < 0.08) {
        tex_color.rgb *= u_color.rgb;
    }

    float luma = dot(tex_color.rgb, vec3(0.299, 0.587, 0.114));
    float warmth = clamp((tex_color.r - tex_color.b) * 1.6, 0.0, 1.0);

    // Base fría para paredes/suelo (0.12 - 0.38) y firma cálida para piel/ropa/electrónica
    float base_temp = 0.12 + luma * 0.22 + (NdotL * heat_falloff * 0.18);
    float organic_heat = warmth * 0.42;

    // Los objetos muy oscuros (monitor, teclado, robot) emiten calor residual electrónico
    float tech_heat = (luma < 0.14) ? 0.38 : 0.0;

    float temperature = clamp(base_temp + organic_heat + tech_heat, 0.0, 1.0);

    // 3. Efecto Fresnel térmico (los bordes pierden calor hacia el aire frío)
    float NdotV = max(0.0, dot(N, V));
    float edge_cooling = smoothstep(0.05, 0.45, NdotV);
    temperature *= mix(0.72, 1.0, edge_cooling);

    vec3 final_color = thermalPalette(temperature);

    // 4. Resaltado al seleccionar un HackeableObject (u_Kd) - Sobrecarga cian/verde ácido
    vec3 kd_excess = max(u_Kd - vec3(1.0), vec3(0.0));
    float is_hovered = clamp(length(kd_excess), 0.0, 1.0);
    if (is_hovered > 0.001) {
        float rim = step(NdotV, 0.35);
        vec3 overload_cyan = vec3(0.15, 1.0, 0.72);
        final_color = mix(final_color, overload_cyan, rim > 0.5 ? 0.90 : 0.40);
    }

    gl_FragColor = vec4(final_color, tex_color.a * u_color.a);
}