#version 330 core

in vec2 uv;

uniform sampler2D sceneTexture;

out vec4 brightColor;

void main() {
	vec3 color = texture(sceneTexture, uv).rgb;
	brightColor = vec4(max(color - vec3(1.0), vec3(0.0)), 1.0);
}
