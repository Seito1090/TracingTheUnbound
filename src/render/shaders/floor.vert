#version 330 core

layout(location = 0) in vec2 corner;

uniform mat4 VP;
uniform mat4 LightMVP;
uniform vec2 center;

out vec2 uv;
out vec3 worldPosition;
out vec4 lightSpacePosition;

const float groundExtent = 500.0;
const float groundHeight = -1.0;

void main() {
	worldPosition = vec3(
		center.x + corner.x * groundExtent,
		groundHeight,
		center.y + corner.y * groundExtent
	);
	uv = worldPosition.xz / 8.0;
	gl_Position = VP * vec4(worldPosition, 1.0);
	lightSpacePosition = LightMVP * vec4(worldPosition, 1.0);
}
