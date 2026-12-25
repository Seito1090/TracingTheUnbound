#version 330 core

layout(location = 0) in vec3 vertexPosition;
layout(location = 2) in vec3 vertexNormal;
layout(location = 3) in vec2 vertexUV;

uniform mat4 MVP;

out vec3 normal;
out vec2 uv;

void main() {
	gl_Position = MVP * vec4(vertexPosition, 1.0);
	normal = vertexNormal;
	uv = vertexUV;
}
