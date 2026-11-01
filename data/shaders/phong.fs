varying vec3 v_position;
varying vec3 v_world_position;
varying vec3 v_normal;
varying vec2 v_uv;
varying vec4 v_color;

uniform vec4 u_color;
uniform vec3 u_light_position;
uniform sampler2D u_texture;

void main()
{
    vec3 light_color = vec3(1.0, 1.0, 0.0); // kd
    float ambient_intensity = 0.2; // Keeps shadowed faces from being pitch black

    // 2. Compute normalized directions
    vec3 L = normalize(u_light_position - v_world_position);
    vec3 N = normalize(v_normal);

    // 3. Lambertian diffuse factor (clamped between 0.0 and 1.0)
    float NdotL = max(0.0, dot(N, L));

    // 4. Combine ambient + diffuse lighting
    vec3 lighting = vec3(ambient_intensity) + (light_color * NdotL);

    // 5. Sample texture and apply tint color
    vec4 tex_color = texture2D(u_texture, v_uv) * u_color;

    // 6. Multiply surface color by lighting factor
    gl_FragColor = vec4(tex_color.rgb * lighting, tex_color.a);
}