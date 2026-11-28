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
    vec3 to_light = u_light_position - v_world_position;
    float dist = length(to_light);
    vec3 L = to_light / max(dist, 0.0001);
    vec3 V = normalize(u_camera_position - v_world_position);
    vec3 H = normalize(L + V); // Blinn-Phong halfway vector (smoother highlights)

    // Smooth windowed falloff (prevents harsh light cutoff and white clipping)
    float d = clamp(dist / max(u_light_radius, 0.001), 0.0, 1.0);
    float smooth_falloff = pow(1.0 - d * d, 2.0);
    float attenuation = u_light_intensity * smooth_falloff;

    // Hemisphere ambient: warm ceiling bounce vs. cool dark floor shadow
    float hemi = N.y * 0.5 + 0.5;
    vec3 sky_ambient = vec3(0.24, 0.22, 0.20);
    vec3 ground_ambient = vec3(0.08, 0.10, 0.14);
    vec3 ambient = mix(ground_ambient, sky_ambient, hemi);

    // Diffuse with subtle wrap lighting so surfaces don't turn pitch-black at grazing angles
    float NdotL = max(0.0, dot(N, L));
    float wrap_diffuse = max(0.0, (dot(N, L) + 0.15) / 1.15);
    vec3 diffuse = u_light_color * mix(NdotL, wrap_diffuse, 0.25);

    // Blinn-Phong specular (cleaner sheen on counter, sink, monitor, and VCR)
    float shininess = 48.0;
    float specular_strength = 0.35;
    float NdotH = max(0.0, dot(N, H));
    float spec = pow(NdotH, shininess) * (NdotL > 0.0 ? 1.0 : 0.0);
    vec3 specular = u_light_color * spec * specular_strength;

    // Subtle cool rim light to separate silhouettes from dark walls/counter
    float fresnel = pow(1.0 - max(0.0, dot(N, V)), 3.5);
    vec3 rim = vec3(0.14, 0.18, 0.24) * fresnel;

    vec3 total_lighting = ambient + ((diffuse + specular) * attenuation) + rim;

    // Sample texture and apply u_color tint cleanly on neutral/white textures
    vec4 tex_color = texture2D(u_texture, v_uv);
    float max_c = max(tex_color.r, max(tex_color.g, tex_color.b));
    float min_c = min(tex_color.r, min(tex_color.g, tex_color.b));
    if (max_c > 0.85 && (max_c - min_c) < 0.08) {
        tex_color.rgb *= u_color.rgb;
    }
    tex_color.a *= u_color.a;

    vec3 final_color = tex_color.rgb * total_lighting;

    // Soft Reinhard tone mapping so white shirts & bright walls keep detail instead of clipping
    final_color = final_color / (1.0 + final_color * 0.35);

    // Apply hover highlight across the entire model (including black/dark areas)
    vec3 highlight_tint = max(u_Kd - vec3(1.0), vec3(0.0));
    final_color = final_color * max(u_Kd, vec3(1.0)) + highlight_tint * 0.4;

    gl_FragColor = vec4(final_color, tex_color.a);
}