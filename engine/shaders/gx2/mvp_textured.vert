#version 450

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec4 aColor;
layout(location = 2) in vec2 aUv;

layout(std140) uniform ProteusTransforms {
    mat4 uMvp;
};

layout(location = 0) out vec4 vColor;
layout(location = 1) out vec2 vUv;

void main() {
    gl_Position = uMvp * vec4(aPosition, 1.0);
    vColor = aColor;
    vUv = aUv;
}
