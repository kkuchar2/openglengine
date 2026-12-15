#version 450 core

in vec4 v_Color;
in vec2 v_UV;

uniform bool u_HasTexture;
layout(binding = 0) uniform sampler2D u_Texture;

out vec4 o_Color;

void main() {
    o_Color = u_HasTexture ? v_Color * texture(u_Texture, v_UV) : v_Color;
}
