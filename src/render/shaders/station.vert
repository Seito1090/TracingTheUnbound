#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 texCoord;

uniform mat4 VP;
uniform mat4 Model;
uniform mat4 LightMVP;

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 uv;
out vec4 lightSpacePosition;

void main() {
    vec4 world = Model * vec4(position, 1.0);
    worldPosition = world.xyz;
    worldNormal = mat3(Model) * normal;   // assumes uniform scale
    uv = texCoord;
    lightSpacePosition = LightMVP * world;
    gl_Position = VP * world;
}
