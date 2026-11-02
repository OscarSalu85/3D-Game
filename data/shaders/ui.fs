varying vec2 v_uv;

uniform sampler2D u_texture;
uniform vec4 u_color;

void main() {
    vec4 tex_color = texture2D(u_texture, v_uv);
    gl_FragColor = tex_color * u_color;
}