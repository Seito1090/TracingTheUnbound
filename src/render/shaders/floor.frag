#version 330 core

in vec3 worldPosition;
in vec3 sphereNormal;
in vec4 lightSpacePosition;

uniform sampler2D floorTexture;
uniform sampler2D aoTexture;
uniform sampler2DShadow shadowMap;
uniform vec3 lightPosition;
uniform vec4 planetCenter;
uniform int planetType;
uniform vec4 planetSpheres[125];  // xyz = center, w = radius
uniform int planetCount;

out vec3 finalColor;

float planetShadow(vec3 lightDirection, float lightDistance) {
    float lit = 1.0;
    for (int i = 0; i < planetCount; i++) {
        if (distance(planetSpheres[i].xyz, planetCenter.xyz) < 0.001) continue;

        vec3 toCenter = planetSpheres[i].xyz - worldPosition;
        float t = dot(toCenter, lightDirection);
        float miss = length(toCenter - lightDirection * t);
        float radius = planetSpheres[i].w;
        float halfChord = sqrt(max(radius * radius - miss * miss, 0.0));
        if (t + halfChord <= 0.0 || t - halfChord >= lightDistance) continue;
        lit *= smoothstep(radius - 0.1, radius + 0.1, miss);
    }
    return lit;
}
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
	vec3 surfaceColor;
	if (planetType < 0) {
		surfaceColor = triplanar(worldPosition, surfaceNormal);
	} else {
		const float PI = 3.14159265358979323846;
		float longitude = atan(surfaceNormal.z, surfaceNormal.x) / (2.0 * PI) + 0.5;
		float latitude = 0.5 - asin(clamp(surfaceNormal.y, -1.0, 1.0)) / PI;
		surfaceColor = texture(floorTexture, vec2(longitude, latitude)).rgb;
	}
	vec3 toLight = lightPosition - worldPosition;
	float lightDistance = length(toLight);
	vec3 lightDirection = toLight / max(lightDistance, 0.0001);
	float diffuse = max(dot(surfaceNormal, lightDirection), 0.0);
	float visibility = shadowVisibility(surfaceNormal, lightDirection);
	visibility *= planetShadow(lightDirection, lightDistance);
	float ao = texture(aoTexture, gl_FragCoord.xy / vec2(textureSize(aoTexture, 0))).r;
	finalColor = surfaceColor * (0.2 * ao + 0.8 * diffuse * visibility);
}
