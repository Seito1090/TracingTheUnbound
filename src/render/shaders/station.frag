#version 330 core
in vec3 worldPosition;
in vec3 worldNormal;
in vec2 uv;
in vec4 lightSpacePosition;

uniform sampler2D colorTexture;
uniform sampler2D aoTexture;
uniform sampler2DShadow shadowMap;
uniform vec4 baseColor;
uniform vec3 lightPosition;

out vec3 finalColor;

void main() {
    vec3 n = length(worldNormal) > 0.0
        ? normalize(worldNormal)
        : normalize(cross(dFdx(worldPosition), dFdy(worldPosition)));
    if (!gl_FrontFacing) n = -n;

    vec3 l = normalize(lightPosition - worldPosition);
    float diffuse = max(dot(n, l), 0.0);

    vec3 p = lightSpacePosition.xyz / lightSpacePosition.w * 0.5 + 0.5;
    float visibility = 1.0;
    if (all(greaterThanEqual(p, vec3(0.0))) && all(lessThanEqual(p, vec3(1.0)))) {
        float bias = max(0.002 * (1.0 - diffuse), 0.0003);
        visibility = texture(shadowMap, vec3(p.xy, p.z - bias));
    }

    float ao = texture(aoTexture, gl_FragCoord.xy / vec2(textureSize(aoTexture, 0))).r;
    vec3 color = texture(colorTexture, uv).rgb * baseColor.rgb;
    finalColor = color * (0.2 * ao + 0.8 * diffuse * visibility);
}
