#version 450 core

layout(location = 0) in vec3 a_Position;
layout(location = 3) in mat4 a_Model;

uniform mat4 u_ViewProj;

out vec3 v_WorldPosition;

void main() {
    vec4 world = a_Model * vec4(a_Position, 1.0);
    v_WorldPosition = world.xyz;
    gl_Position = u_ViewProj * world;
}
