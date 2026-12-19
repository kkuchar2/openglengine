// ==== Common ====
// Code in the Common tab is placed before Main.
float circle(vec2 p, vec2 c, float r) {
    return smoothstep(r, r * 0.6, length(p - c));
}
// ==== Main ====
// u_main is the previous frame: draw a moving dot and fade the old image for trails.
// Drag with the left mouse button in the preview to paint.

uniform float u_fade;   //0.97, [0.8, 1.0]
uniform vec3  u_color;  //0.2, 0.8, 1.0, [0.0, 1.0] color

void main() {
    vec2 uv = gl_FragCoord.xy / u_resolution.xy;
    vec2 p = gl_FragCoord.xy / u_resolution.y;
    vec2 orbit = vec2(0.5 * u_resolution.x / u_resolution.y, 0.5) + 0.3 * vec2(cos(u_time * 1.7), sin(u_time * 2.3));
    float spot = circle(p, orbit, 0.03);
    if (u_mouse.z > 0.0) {
        spot = max(spot, circle(p, u_mouse.xy / u_resolution.y, 0.02));
    }
    vec3 previous = texture(u_main, uv).rgb * u_fade;
    fragColor = vec4(max(previous, u_color * spot), 1.0);
}
