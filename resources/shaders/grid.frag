#version 450 core

// Anti-aliased world-space grid on the XZ plane with X (red) and Z (blue) axes.

in vec3 v_WorldPosition;

uniform vec3 u_CameraPos;

out vec4 o_Color;

float gridLines(vec2 coord, float spacing) {
    vec2 scaled = coord / spacing;
    vec2 width = fwidth(scaled);
    vec2 distanceToLine = abs(fract(scaled - 0.5) - 0.5) / max(width, vec2(1e-5));
    return 1.0 - min(min(distanceToLine.x, distanceToLine.y), 1.0);
}

void main() {
    vec2 p = v_WorldPosition.xz;

    float minor = gridLines(p, 1.0);
    float major = gridLines(p, 10.0);

    vec3 color = vec3(0.55);
    float alpha = max(minor * 0.18, major * 0.45);

    vec2 axisWidth = fwidth(p) * 1.5;
    if (abs(p.y) < axisWidth.y) { color = vec3(0.95, 0.25, 0.25); alpha = 0.9; } // X axis (z = 0)
    if (abs(p.x) < axisWidth.x) { color = vec3(0.25, 0.45, 0.95); alpha = 0.9; } // Z axis (x = 0)

    float distanceFade = 1.0 - smoothstep(60.0, 600.0, length(v_WorldPosition - u_CameraPos));
    alpha *= distanceFade;

    if (alpha < 0.005) {
        discard;
    }
    o_Color = vec4(color, alpha);
}
