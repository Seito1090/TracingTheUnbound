#version 330 core

in vec2 uv;

uniform sampler2D floorTexture;

out vec3 finalColor;

void main() {
	vec3 snow = texture(floorTexture, uv).rgb;
	finalColor = snow * 0.9;
}
