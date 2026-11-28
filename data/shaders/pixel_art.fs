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

    // 1. Iluminación escalonada en 4 niveles estilo consola portátil
    float d = clamp(dist / max(u_light_radius, 0.001), 0.0, 1.0);
    float attenuation = u_light_intensity * pow(1.0 - d * d, 1.3);
    float NdotL = max(0.0, dot(N, L));
    float raw_light = clamp(0.25 + NdotL * attenuation * 0.95, 0.0, 1.0);
    float stepped_light = floor(raw_light * 4.0 + 0.5) / 4.0;

    // 2. Textura base y cuantización de paleta (efecto 16-bit limpio)
    vec4 tex_color = texture2D(u_texture, v_uv);
    float max_c = max(tex_color.r, max(tex_color.g, tex_color.b));
    float min_c = min(tex_color.r, min(tex_color.g, tex_color.b));
    if (max_c > 0.85 && (max_c - min_c) < 0.08) {
        tex_color.rgb *= u_color.rgb;
    }

    // Mosaico sutil en pantalla (bloques de 3x3 píxeles) mediante patrón de sub-píxel
    vec2 pixel_grid = floor(gl_FragCoord.xy / 3.0);
    float checker = mod(pixel_grid.x + pixel_grid.y, 2.0);
    float dither_nudge = (checker - 0.5) * 0.06;

    vec3 lit = tex_color.rgb * stepped_light * mix(vec3(1.0), u_light_color, 0.35) + dither_nudge;
    // Reducir paleta a 6 niveles por canal RGB
    vec3 retro_palette = floor(clamp(lit, 0.0, 1.0) * 6.0 + 0.5) / 6.0;

    // 3. Contorno oscuro pixelado en siluetas
    float NdotV = max(0.0, dot(N, V));
    float outline = step(NdotV, 0.22);
    vec3 final_color = mix(retro_palette, vec3(0.08, 0.07, 0.12), outline * 0.88);

    // 4. Resaltado HackeableObject (u_Kd) - Verde/Cian retro brillante
    vec3 kd_excess = max(u_Kd - vec3(1.0), vec3(0.0));
    if (length(kd_excess) > 0.001) {
        vec3 select_col = vec3(0.20, 1.0, 0.55);
        final_color = mix(final_color, select_col, outline > 0.5 ? 1.0 : 0.40);
    }

    gl_FragColor = vec4(final_color, tex_color.a * u_color.a);
}