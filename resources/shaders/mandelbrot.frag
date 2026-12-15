#version 450 core

// Animated Mandelbrot set, mapped onto the mesh UVs. Use with lit.vert.

in VertexData {
    vec3 worldPosition;
    vec3 normal;
    vec2 uv;
    vec4 color;
} fs_in;

uniform float u_Time;

out vec4 o_Color;

const int kMaxIterations = 128;

void main() {
    // Map UV [0,1]^2 to the interesting part of the complex plane, slowly breathing.
    float zoom = 1.0 + 0.35 * sin(u_Time * 0.3);
    vec2 c = (fs_in.uv - 0.5) * vec2(3.0, 3.0) / zoom + vec2(-0.6, 0.0);

    vec2 z = vec2(0.0);
    int i = 0;
    for (; i < kMaxIterations && dot(z, z) <= 4.0; ++i) {
        z = vec2(z.x * z.x - z.y * z.y, 2.0 * z.x * z.y) + c;
    }

    if (i == kMaxIterations) {
        o_Color = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    // Smooth iteration count for banding-free colors.
    float smoothed = float(i) - log2(log2(dot(z, z))) + 4.0;
    float t = smoothed / float(kMaxIterations);
    vec3 palette = 0.5 + 0.5 * cos(6.2831 * (vec3(0.0, 0.33, 0.67) + t * 3.0 + u_Time * 0.05));
    o_Color = vec4(palette * fs_in.color.rgb, 1.0);
}
