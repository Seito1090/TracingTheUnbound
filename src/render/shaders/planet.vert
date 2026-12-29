#version 330 core
layout(location = 0) in vec3 direction;

uniform mat4 VP;
uniform mat4 LightMVP;
uniform vec4 planetCenter;   // xyz = center, w = radius

out vec3 worldPosition;
out vec3 sphereNormal;
out vec4 lightSpacePosition;

void main() {
    sphereNormal = direction;
    worldPosition = planetCenter.xyz + direction * planetCenter.w;
    lightSpacePosition = LightMVP * vec4(worldPosition, 1.0);
    gl_Position = VP * vec4(worldPosition, 1.0);
}
