#version 450 core

// No vertex attributes: each vertex reads its particle straight from the simulation buffer.
struct Particle {
    vec4 position;
    vec4 velocity;
};

layout(std430, binding = 0) readonly buffer Particles {
    Particle particles[];
};

uniform mat4 u_ViewProj;
uniform vec3 u_Origin;
uniform float u_PointSize;
uniform float u_Brightness;

out vec3 v_Color;

// Slow particles are deep blue, fast ones go through cyan and orange to white.
vec3 palette(float t) {
    vec3 color = mix(vec3(0.08, 0.2, 1.0), vec3(0.1, 0.85, 1.0), smoothstep(0.0, 0.35, t));
    color = mix(color, vec3(1.0, 0.5, 0.12), smoothstep(0.35, 0.7, t));
    return mix(color, vec3(1.0, 0.95, 0.9), smoothstep(0.7, 1.0, t));
}

void main() {
    Particle particle = particles[gl_VertexID];
    gl_Position = u_ViewProj * vec4(particle.position.xyz + u_Origin, 1.0);
    gl_PointSize = u_PointSize;

    float speed = length(particle.velocity.xyz);
    // Per-particle variation keeps flat-colored regions from banding.
    float variation = 0.75 + 0.5 * particle.position.w;
    v_Color = palette(clamp(speed / 35.0, 0.0, 1.0)) * u_Brightness * variation;
}
