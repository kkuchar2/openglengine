#version 450 core

layout(location = 0) in vec3 a_Position;

uniform mat4 u_View;
uniform mat4 u_Projection;

out vec3 v_Direction;

void main() {
    v_Direction = a_Position;
    // Drop the translation so the sky stays at infinity; z = w puts it on the far plane.
    vec4 position = u_Projection * mat4(mat3(u_View)) * vec4(a_Position, 1.0);
    gl_Position = position.xyww;
}
