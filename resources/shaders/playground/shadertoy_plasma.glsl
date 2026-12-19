// Shadertoy style: mainImage + iTime / iResolution / iMouse also work.

void mainImage(out vec4 fragColor, in vec2 fragCoord) {
    vec2 uv = fragCoord / iResolution.xy;
    vec2 p = uv * 6.0 - 3.0 + iMouse.xy / iResolution.xy;
    float v = sin(p.x + iTime) + sin(p.y * 1.3 - iTime * 0.7) + sin(length(p) * 2.0 - iTime * 1.5);
    vec3 col = 0.5 + 0.5 * cos(v + vec3(0.0, 2.1, 4.2));
    fragColor = vec4(col, 1.0);
}
