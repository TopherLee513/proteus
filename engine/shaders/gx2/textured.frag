#version 450

layout(location = 0) in vec4 vColor;
layout(location = 1) in vec2 vUv;

uniform sampler2D uTexture;
out vec4 outColor;

void main() {
    outColor = texture(uTexture, vUv) * vColor;
}
