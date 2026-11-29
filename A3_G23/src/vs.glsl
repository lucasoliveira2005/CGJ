#version 460 core

in vec3 inPosition;
in vec3 inNormal;
in vec2 inTexcoord;

out vec3 exPosition;
out vec2 exTexcoord;
out vec3 exNormal;

uniform mat4 ModelMatrix;

uniform Camera {
   mat4 ViewMatrix;
   mat4 ProjectionMatrix;
};

void main(void)
{
    exPosition = inPosition;
    exTexcoord = inTexcoord;
    exNormal = inNormal;

    vec4 MCPosition = vec4(inPosition, 1.0);
    gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * MCPosition;
}