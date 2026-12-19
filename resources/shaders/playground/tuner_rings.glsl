// fragcoord.xyz style: void main + fragColor + u_* uniforms.
// Uniforms with a trailing comment become controls in the Shader Params window.

uniform float u_speed;   //1.0, [0.0, 4.0]
uniform float u_rings;   //6.0, [1.0, 20.0]
uniform vec3  u_tint;    //1.0, 0.55, 0.2, [0.0, 1.0] color
uniform vec2  u_dir;     //0.7, 0.7, [-1.0, 1.0] ring

void main() {
    vec2 p = (gl_FragCoord.xy * 2.0 - u_resolution.xy) / min(u_resolution.x, u_resolution.y);
    vec2 m = u_mouse.z > 0.0 ? (u_mouse.xy * 2.0 - u_resolution.xy) / min(u_resolution.x, u_resolution.y) : vec2(0.0);
    float t = u_time * u_speed;
    float d = length(p - m);
    float wave = 0.5 + 0.5 * sin(d * u_rings * 3.14159 - t * 3.0 + dot(p, u_dir) * 2.0);
    vec3 col = mix(vec3(0.05, 0.07, 0.12), u_tint, wave * smoothstep(1.6, 0.0, d));
    fragColor = vec4(col, 1.0);
}
