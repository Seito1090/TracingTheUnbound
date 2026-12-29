#version 330 core
in vec2 uv;
uniform sampler2D image;
out vec3 finalColor;
void main() {
    finalColor = texture(image, uv).rgb;
}
