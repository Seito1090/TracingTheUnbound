#version 330 core

in vec3 normal;
in vec2 uv;

uniform sampler2D diffuseTexture;

out vec3 finalColor;

void main() {
	vec3 lightDirection = normalize(vec3(-0.4, 0.8, 0.6));
	float diffuse = max(dot(normalize(normal), lightDirection), 0.0);
	vec3 albedo = texture(diffuseTexture, uv).rgb;
	finalColor = albedo * (0.25 + 0.75 * diffuse);
}
