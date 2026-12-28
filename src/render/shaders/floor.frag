#version 330 core

in vec3 worldPosition;
in vec3 sphereNormal;
in vec4 lightSpacePosition;

uniform sampler2D floorTexture;
uniform sampler2D aoTexture;
uniform sampler2DShadow shadowMap;
uniform vec3 lightPosition;

out vec3 finalColor;

float shadowVisibility(vec3 surfaceNormal, vec3 lightDirection) {
	vec3 projected = lightSpacePosition.xyz / lightSpacePosition.w;
	projected = projected * 0.5 + 0.5;
	if (any(lessThan(projected, vec3(0.0))) || any(greaterThan(projected, vec3(1.0)))) {
		return 1.0;
	}

	float bias = max(0.0005 * (1.0 - dot(surfaceNormal, lightDirection)), 0.0001);
	vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
	float visibility = 0.0;
	const float weights[3] = float[3](1.0, 2.0, 1.0);
	for (int x = -1; x <= 1; ++x) {
		for (int y = -1; y <= 1; ++y) {
			visibility += weights[x + 1] * weights[y + 1] * texture(
				shadowMap,
				vec3(projected.xy + vec2(x, y) * texelSize, projected.z - bias));
		}
	}
	return visibility / 16.0;
}

// Project the texture along the three axes, so there are no poles or seams
vec3 triplanar(vec3 p, vec3 n) {
	vec3 w = pow(abs(n), vec3(4.0));
	w /= w.x + w.y + w.z;
	const float scale = 0.25;
	return texture(floorTexture, p.zy * scale).rgb * w.x
	     + texture(floorTexture, p.xz * scale).rgb * w.y
	     + texture(floorTexture, p.xy * scale).rgb * w.z;
}

void main() {
	vec3 surfaceNormal = normalize(sphereNormal);
	vec3 snow = triplanar(worldPosition, surfaceNormal);
	vec3 lightDirection = normalize(lightPosition - worldPosition);
	float diffuse = max(dot(surfaceNormal, lightDirection), 0.0);
	float visibility = shadowVisibility(surfaceNormal, lightDirection);
	float ao = texture(aoTexture, gl_FragCoord.xy / vec2(textureSize(aoTexture, 0))).r;
	finalColor = snow * (0.2 * ao + 0.8 * diffuse * visibility);
}
