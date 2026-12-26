#version 330 core

in vec2 uv;

uniform sampler2D sceneTexture;
uniform sampler2D bloomTexture;
uniform float bloomStrength;

out vec4 finalColor;

void main() {
	vec3 scene = texture(sceneTexture, uv).rgb;
	vec3 bloom = texture(bloomTexture, uv).rgb;
	finalColor = vec4(clamp(scene + bloomStrength * bloom, 0.0, 1.0), 1.0);
}
