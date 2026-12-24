#version 460 core

in vec3 inPosition;
in vec3 inNormal;

out vec3 exPosition;
out vec3 exNormal;

uniform mat4 ModelMatrix;

uniform Camera {
    mat4 ViewMatrix;
    mat4 ProjectionMatrix;
};

void main(void)
{
    vec4 worldPos = ModelMatrix * vec4(inPosition, 1.0);
    exPosition = vec3(worldPos);

    exNormal = mat3(transpose(inverse(ModelMatrix))) * inNormal;

    gl_Position = ProjectionMatrix * ViewMatrix * worldPos;
}