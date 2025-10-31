#version 330 core

precision highp float;

in vec3 exPosition;
uniform samplerCube textCubeMap;
out vec4 outColor;

void main(void)
{
    outColor = texture(textCubeMap, exPosition);
}
