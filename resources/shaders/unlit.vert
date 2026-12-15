#version 450 core

layout(location = 0) in vec3 a_Position;
layout(location = 2) in vec2 a_UV;
layout(location = 3) in mat4 a_Model;
layout(location = 7) in vec4 a_Color;

uniform mat4 u_ViewProj;

out vec4 v_Color;
out vec2 v_UV;

void main() {
    v_Color = a_Color;
    v_UV = a_UV;
    gl_Position = u_ViewProj * a_Model * vec4(a_Position, 1.0);
}
