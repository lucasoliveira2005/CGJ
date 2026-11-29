#version 460 core


in vec3 exNormal;
out vec4 FragmentColor;

uniform vec3 baseColor;


vec3 normalColor(void) {
    return (exNormal + vec3(1.0)) * 0.5;
}

void main(void)
{
    float shade = 0.70 + 0.15 * exNormal.y + 0.10 * exNormal.x + 0.05 * exNormal.z;
    FragmentColor = vec4(baseColor * clamp(shade, 0.5, 1.15), 1.0);
}