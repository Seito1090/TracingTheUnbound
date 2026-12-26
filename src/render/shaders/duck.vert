#version 330 core

layout(location = 0) in vec3 vertexPosition;
layout(location = 2) in vec3 vertexNormal;
layout(location = 3) in vec2 vertexUV;

uniform mat4 MVP;
uniform mat4 Model;
uniform mat4 LightMVP;

out vec3 normal;
out vec3 worldPosition;
out vec4 lightSpacePosition;
out vec2 uv;

void main() {
	vec4 position = vec4(vertexPosition, 1.0);
	gl_Position = MVP * position;
	worldPosition = (Model * position).xyz;
	normal = mat3(transpose(inverse(Model))) * vertexNormal;
	lightSpacePosition = LightMVP * Model * position;
	uv = vertexUV;
}
