#ifndef ORBITAL_HPP
#define ORBITAL_HPP

#include "../mgl/mgl.hpp"

class OrbitalCamera
{
public:
    glm::vec3 target = glm::vec3(0.0f);
    GLfloat radius = 350.0f;
    glm::quat orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    GLfloat sensitivity = 0.005f;
    GLfloat zoomSpeed = 5.0f;
    GLfloat panSpeed = 1.0f;

    GLfloat fov = 45.0f;
    GLfloat nearPlane = 0.1f;
    GLfloat farPlane = 5000.0f;
    GLboolean isOrthographic = false;

    GLboolean isRotating = false;
    GLdouble lastMouseX = 0.0;
    GLdouble lastMouseY = 0.0;

    GLboolean isPanning = false;
    glm::vec3 sceneOffset = glm::vec3(0.0f);

    OrbitalCamera(const glm::vec3 &target, GLfloat radius = 350.0f, float yawDeg = 0.0f, float pitchDeg = 0.0f)
        : target(target), radius(radius)
    {
        glm::quat qYaw = glm::angleAxis(glm::radians(yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::quat qPitch = glm::angleAxis(glm::radians(pitchDeg), glm::vec3(1.0f, 0.0f, 0.0f));
        orientation = glm::normalize(qYaw * qPitch);
    }

    void startRotation(double xpos, double ypos)
    {
        isRotating = true;
        lastMouseX = xpos;
        lastMouseY = ypos;
    }

    void stopRotation()
    {
        isRotating = false;
    }

    void startPanning(double xpos, double ypos)
    {
        isPanning = true;
        lastMouseX = xpos;
        lastMouseY = ypos;
    }

    void stopPanning()
    {
        isPanning = false;
    }

    void updateCursor(double xpos, double ypos)
    {
        if (isRotating)
        {
            float deltaX = -static_cast<float>(xpos - lastMouseX) * sensitivity;
            float deltaY = -static_cast<float>(ypos - lastMouseY) * sensitivity;

            glm::quat qX = glm::angleAxis(deltaX, glm::vec3(0.0f, 1.0f, 0.0f));
            glm::quat qY = glm::angleAxis(deltaY, glm::vec3(1.0f, 0.0f, 0.0f));

            orientation = glm::normalize(qX * orientation * qY);
        }

        if (isPanning)
        {
            float deltaX = -static_cast<float>(xpos - lastMouseX) * panSpeed;
            float deltaY = -static_cast<float>(ypos - lastMouseY) * panSpeed;

            glm::vec3 right = orientation * glm::vec3(1.0f, 0.0f, 0.0f);
            glm::vec3 up = orientation * glm::vec3(0.0f, 1.0f, 0.0f);

            target -= (-right * deltaX + up * deltaY);
        }
        lastMouseX = xpos;
        lastMouseY = ypos;
    }

    void zoom(float offset)
    {
        radius = std::clamp(radius - offset * zoomSpeed, 50.0f, 2500.0f);
    }

    void toggleProjection()
    {
        isOrthographic = !isOrthographic;
    }

    glm::vec3 getPosition() const
    {
        return target + (orientation * glm::vec3(0.0f, 0.0f, radius));
    }

    glm::mat4 getViewMatrix() const
    {
        glm::vec3 up = orientation * glm::vec3(0.0f, 1.0f, 0.0f);
        return glm::lookAt(getPosition(), target, up);
    }

    glm::mat4 getProjectionMatrix(float aspectRatio) const
    {
        if (!isOrthographic)
            return glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);

        GLfloat orthoHeight = radius * std::tan(glm::radians(fov) * 0.5f);
        GLfloat orthoWidth = orthoHeight * (aspectRatio);
        return glm::ortho(-orthoWidth, orthoWidth, -orthoHeight, orthoHeight, -farPlane, farPlane);
    }
};

#endif
