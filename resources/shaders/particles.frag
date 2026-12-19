#version 450 core

in vec3 v_Color;

uniform float u_PointSize;

out vec4 o_Color;

void main() {
    float falloff = 1.0;
    if (u_PointSize > 1.5) {
        // Soft round sprite for bigger points.
        vec2 offset = gl_PointCoord * 2.0 - 1.0;
        falloff = max(1.0 - dot(offset, offset), 0.0);
        if (falloff <= 0.0) {
            discard;
        }
    }
    o_Color = vec4(v_Color * falloff, 1.0); // blended additively
}
