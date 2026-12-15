#version 450 core

in VertexData {
    vec3 worldPosition;
    vec3 normal;
    vec2 uv;
    vec4 color;
} fs_in;

uniform vec3 u_CameraPos;
uniform vec3 u_LightPos;
uniform vec3 u_LightColor;
uniform float u_Ambient;
uniform bool u_ShowNormals;
uniform bool u_HasTexture;
layout(binding = 0) uniform sampler2D u_Texture;

out vec4 o_Color;

void main() {
    vec3 normal = normalize(fs_in.normal);
    if (!gl_FrontFacing) {
        normal = -normal; // light back faces of open meshes correctly
    }

    if (u_ShowNormals) {
        o_Color = vec4(normal * 0.5 + 0.5, 1.0);
        return;
    }

    vec4 base = fs_in.color;
    if (u_HasTexture) {
        base *= texture(u_Texture, fs_in.uv);
    }

    // Blinn-Phong with a single point light.
    vec3 toLight = normalize(u_LightPos - fs_in.worldPosition);
    vec3 toCamera = normalize(u_CameraPos - fs_in.worldPosition);
    vec3 halfway = normalize(toLight + toCamera);

    float diffuse = max(dot(normal, toLight), 0.0);
    float specular = pow(max(dot(normal, halfway), 0.0), 64.0) * 0.4;

    vec3 color = (u_Ambient + diffuse) * base.rgb * u_LightColor + specular * u_LightColor;
    o_Color = vec4(color, base.a);
}
