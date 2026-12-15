#version 450 core

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec3 a_Normal;
layout(location = 2) in vec2 a_UV;
layout(location = 3) in mat4 a_Model; // per instance, locations 3-6
layout(location = 7) in vec4 a_Color; // per instance

uniform mat4 u_ViewProj;

out VertexData {
    vec3 worldPosition;
    vec3 normal;
    vec2 uv;
    vec4 color;
} vs_out;

void main() {
    vec4 world = a_Model * vec4(a_Position, 1.0);
    vs_out.worldPosition = world.xyz;
    vs_out.normal = transpose(inverse(mat3(a_Model))) * a_Normal;
    vs_out.uv = a_UV;
    vs_out.color = a_Color;
    gl_Position = u_ViewProj * world;
}
