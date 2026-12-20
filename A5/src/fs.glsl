#version 460 core

in vec3 exPosition;
in vec2 exTexcoord;
in vec3 exNormal;

out vec4 FragmentColor;

uniform vec3 baseColor;
uniform bool isTransparent;

void main(void)
{
    if (isTransparent) {
    vec3 normal = normalize(exNormal);
    // quanto mais de lado a face estiver, mais visível fica a borda
    float edge = 1.0 - abs(normal.z); 
    float alpha = mix(0.05, 0.45, pow(edge, 2.0));

    FragmentColor = vec4(1.0, 1.0, 1.0, alpha);
} else {
        vec3 normal = normalize(exNormal);

        float faceId = dot(normal, normalize(vec3(0.73, 0.52, -0.44)));

        float shade = mix(0.38, 1.12, faceId * 0.5 + 0.5);

        vec3 hueShift = vec3(
            0.18 * normal.x - 0.14 * normal.z,
            0.16 * normal.y + 0.14 * normal.z,
            0.18 * normal.z - 0.16 * normal.y
        );

        float highlight = smoothstep(0.35, 0.95, faceId) * 0.35;

        vec3 finalColor = mix(baseColor * shade + hueShift, vec3(1.0), highlight);
        FragmentColor = vec4(clamp(finalColor, 0.0, 1.0), 1.0);
    }
}