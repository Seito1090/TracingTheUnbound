#version 330 core
layout(location = 0) in vec3 vertexPosition;
layout(location = 3) in vec4 joints;
layout(location = 4) in vec4 weights;
uniform mat4 MVP;
uniform mat4 jointMatrices[64];
void main() {
    mat4 skin = weights.x * jointMatrices[int(joints.x)]
              + weights.y * jointMatrices[int(joints.y)]
              + weights.z * jointMatrices[int(joints.z)]
              + weights.w * jointMatrices[int(joints.w)];
    gl_Position = MVP * skin * vec4(vertexPosition, 1.0);
}
