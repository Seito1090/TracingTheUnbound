#version 330 core

in vec3 normal;
in vec3 worldPosition;
in vec4 lightSpacePosition;
in vec2 uv;

uniform sampler2D diffuseTexture;
uniform sampler2DShadow shadowMap;
uniform vec3 lightPosition;

out vec3 finalColor;

float shadowVisibility(vec3 surfaceNormal, vec3 lightDirection) {
	vec3 projected = lightSpacePosition.xyz / lightSpacePosition.w;
	projected = projected * 0.5 + 0.5;
	if (projected.z < 0.0 || projected.z > 1.0 ||
		projected.x < 0.0 || projected.x > 1.0 ||
		projected.y < 0.0 || projected.y > 1.0) {
		return 1.0;
	}

	float bias = max(0.0005 * (1.0 - dot(surfaceNormal, lightDirection)), 0.0001);
	vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
	float visibility = 0.0;
	float totalWeight = 0.0;
	const float weights[3] = float[3](1.0, 2.0, 1.0);
	for (int x = -1; x <= 1; ++x) {
		for (int y = -1; y <= 1; ++y) {
			float weight = weights[x + 1] * weights[y + 1];
			visibility += texture(
				shadowMap,
				vec3(projected.xy + vec2(x, y) * texelSize, projected.z - bias)
			) * weight;
			totalWeight += weight;
		}
	}
	return visibility / totalWeight;
}

void main() {
	vec3 lightDirection = normalize(lightPosition - worldPosition);
	vec3 surfaceNormal = normalize(normal);
	float diffuse = max(dot(surfaceNormal, lightDirection), 0.0);
	float visibility = shadowVisibility(surfaceNormal, lightDirection);
	vec3 albedo = texture(diffuseTexture, uv).rgb;
	finalColor = albedo * (0.25 + 0.75 * diffuse * visibility);
}
