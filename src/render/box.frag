#version 330 core

in vec3 color;
in vec3 worldPosition;
in vec3 worldNormal; 
in vec4 lightSpacePosition;
in vec2 texcoord;

out vec3 finalColor;

uniform vec3 lightPosition;
uniform vec3 lightIntensity;
uniform sampler2D shadowMap;
uniform sampler2D diffuseTexture;
uniform bool useTexture;

void main()
{
	vec3 normal = normalize(worldNormal);
	vec3 toLight = lightPosition - worldPosition;
	float distanceSquared = max(dot(toLight, toLight), 0.0001);
	vec3 lightDirection = normalize(toLight);

	// Lambertian BRDF.
	float cosine = max(dot(normal, lightDirection), 0.0);
	vec3 irradiance = lightIntensity * cosine / distanceSquared;

	vec3 shadowCoordinates = lightSpacePosition.xyz / lightSpacePosition.w;
	shadowCoordinates = shadowCoordinates * 0.5 + 0.5;
	float shadow = 1.0;

	if (shadowCoordinates.x >= 0.0 && shadowCoordinates.x <= 1.0 &&
		shadowCoordinates.y >= 0.0 && shadowCoordinates.y <= 1.0 &&
		shadowCoordinates.z >= 0.0 && shadowCoordinates.z <= 1.0) {
		float closestDepth = texture(shadowMap, shadowCoordinates.xy).r;
		shadow = shadowCoordinates.z >= closestDepth + 1e-3
			? 0.2
			: 1.0;
	}

	vec3 albedo = useTexture ? texture(diffuseTexture, texcoord).rgb : color;
	vec3 radiance = albedo * irradiance * shadow / 3.14;

	// Reinhard tone mapping 
	vec3 tone = radiance / (1.0 + radiance);

	// sRGB 
	finalColor = pow(tone,vec3(1.0/ 2.2));
}
