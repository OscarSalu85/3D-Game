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
    float dist = length(u_light_position - v_world_position);
    float d = clamp(dist / u_light_radius, 0.0, 1.0);
    float attenuation = u_light_intensity * (1.0 - d * d);

    float ambient = 0.2;

    vec3 N = normalize(v_normal);
    vec3 L = normalize(u_light_position - v_world_position);
    vec3 V = normalize(u_camera_position - v_world_position);
    vec3 R = reflect(-L, N);

    float NdotL = max(0.0, dot(N, L));
    vec3 diffuse = u_light_color * NdotL;

    float shininess = 32.0;
    float specular_strength = 0.5;
    
    float RdotV = max(0.0, dot(R, V));
    float spec = pow(RdotV, shininess) * (NdotL > 0.0 ? 1.0 : 0.0);
    vec3 specular = u_light_color * spec * specular_strength;

    vec3 total_lighting = vec3(ambient) + ((diffuse + specular) * attenuation);

    vec4 tex_color = texture2D(u_texture, v_uv);
    float dotprod = dot(normalize(tex_color), normalize(vec4(1,1,1,1)));
    if(dotprod >= 0.95 && dotprod < 1.1){
        tex_color = tex_color * u_color;
    }

    vec3 final_color = tex_color.rgb * total_lighting;

    // apply hover highlight across the entire model (including black/dark areas)
    vec3 highlight_tint = max(u_Kd - vec3(1.0), vec3(0.0));
    final_color = final_color * max(u_Kd, vec3(1.0)) + highlight_tint * 0.4;

    gl_FragColor = vec4(final_color, tex_color.a);
}