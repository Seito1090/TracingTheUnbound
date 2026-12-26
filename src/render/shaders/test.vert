#version 330 core

// Input
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexColor;
layout(location = 2) in vec3 vertexNormal;

// Output data, to be interpolated for each fragment
out vec3 color;
out vec3 worldPosition;
out vec3 normal;
out vec4 lightSpacePosition;

uniform mat4 MVP;
uniform mat4 Model;
uniform mat4 LightMVP;

void main() {
    vec4 position = vec4(vertexPosition, 1.0);
    gl_Position = MVP * position;
    worldPosition = (Model * position).xyz;
    normal = mat3(transpose(inverse(Model))) * vertexNormal;
    lightSpacePosition = LightMVP * Model * position;

    color = vertexColor;
}
