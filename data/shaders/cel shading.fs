varying vec3 v_position;
varying vec3 v_world_position;
varying vec3 v_normal;
varying vec2 v_uv;
varying vec4 v_color;

uniform vec4 u_color;
uniform vec3 u_light_position;
uniform vec3 u_light_color;
uniform float u_light_intensity;
uniform float u_light_radius;
uniform sampler2D u_texture;

void main()
{
    float dist = length(u_light_position - v_world_position);
    float d = clamp(dist / u_light_radius, 0.0, 1.0);
    float attenuation = u_light_intensity * (1.0 - d * d);

    float ambient = 0.2;
    vec3 L = normalize(u_light_position - v_world_position);
    vec3 N = normalize(v_normal);
    float NdotL = max(0.0, dot(N, L));
    if(NdotL >= 0.5) NdotL = 1;
    else NdotL = 0.1;
    vec3 lighting = vec3(ambient) + (u_light_color * NdotL * attenuation);
    vec4 tex_color = texture2D(u_texture, v_uv) * u_color;
    gl_FragColor = vec4(tex_color.rgb * lighting, tex_color.a);
}