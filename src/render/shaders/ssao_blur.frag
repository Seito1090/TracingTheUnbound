#version 330 core
out float result;
uniform sampler2D aoInput;

void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 last = textureSize(aoInput, 0) - 1;
    float sum = 0.0;
    for (int x = -2; x < 2; x++)
        for (int y = -2; y < 2; y++)
            sum += texelFetch(aoInput, clamp(p + ivec2(x, y), ivec2(0), last), 0).r;
    result = sum / 16.0;
}
