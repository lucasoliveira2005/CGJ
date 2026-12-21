#version 460 core

in vec3 exTexCoords;
out vec4 FragmentColor;

uniform samplerCube uEnvMap;

void main(void)
{
    FragmentColor = vec4(texture(uEnvMap, exTexCoords).rgb, 1.0);
}