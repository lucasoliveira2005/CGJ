#version 460 core

in vec3 inPosition;

out vec3 exTexCoords;

uniform Camera {
    mat4 ViewMatrix;
    mat4 ProjectionMatrix;
};

void main(void)
{
    exTexCoords = inPosition;
    mat4 rotView = mat4(mat3(ViewMatrix));
    vec4 pos = ProjectionMatrix * rotView * vec4(inPosition, 1.0);
    gl_Position = pos.xyww;
}