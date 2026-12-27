#version 330 core
out float ao;

uniform sampler2D depthTexture;
uniform mat4 projection;
uniform mat4 inverseProjection;
uniform vec3 samples[32];

const float radius = 0.5;
const float bias = 0.025;

vec3 viewPosition(vec2 uv) {
    float depth = texture(depthTexture, uv).r;
    vec4 p = inverseProjection * vec4(vec3(uv, depth) * 2.0 - 1.0, 1.0);
    return p.xyz / p.w;
}

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

void main() {
    vec2 uv = gl_FragCoord.xy / vec2(textureSize(depthTexture, 0));
    vec3 P = viewPosition(uv);
    vec3 N = normalize(cross(dFdx(P), dFdy(P)));
    if (texture(depthTexture, uv).r >= 1.0) { ao = 1.0; return; }

    // Random basis around the normal
    float angle = 6.2831853 * hash(gl_FragCoord.xy);
    vec3 v = vec3(cos(angle), sin(angle), 0.0);
    vec3 T = normalize(v - N * dot(v, N));
    mat3 TBN = mat3(T, cross(N, T), N);

    float occlusion = 0.0;
    for (int i = 0; i < 32; i++) {
        vec3 S = P + TBN * samples[i] * radius;
        vec4 clip = projection * vec4(S, 1.0);
        float sceneZ = viewPosition(clip.xy / clip.w * 0.5 + 0.5).z;
        float hidden = sceneZ >= S.z + bias ? 1.0 : 0.0;
        float nearby = smoothstep(0.0, 1.0, radius / max(abs(P.z - sceneZ), 0.0001));
        occlusion += hidden * nearby;
    }
    ao = 1.0 - occlusion / 32.0;
}
