#ifndef ORBITAL_HPP
#define ORBITAL_HPP

#include "../mgl/mgl.hpp"

class OrbitalCamera {
public:
    glm::vec3 target = glm::vec3(0.0f);
    GLfloat radius = 350.0f;
    glm::quat orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    GLfloat sensitivity = 0.01f;
    GLfloat zoomSpeed = 10.0f;

    GLfloat fov = 45.0f;
    GLfloat nearPlane = 0.1f;
    GLfloat farPlane = 1000.0f;
    GLboolean isOrthographic = false;

    GLboolean isRotating = false;
    GLdouble lastMouseX = 0.0;
    GLdouble lastMouseY = 0.0;

    OrbitalCamera(const glm::vec3 &target)
        : target(target) {}

    void startRotation(double xpos, double ypos) {
        isRotating = true;
        lastMouseX = xpos;
        lastMouseY = ypos;
    }

    void stopRotation() {
        isRotating = false;
    }

    void updateCursor(double xpos, double ypos) {
        if (isRotating) {
            float deltaX = -static_cast<float>(xpos - lastMouseX) * sensitivity;
            float deltaY = -static_cast<float>(ypos - lastMouseY) * sensitivity;

            glm::quat qX = glm::angleAxis(deltaX, glm::vec3(0.0f, 1.0f, 0.0f));
            glm::quat qY = glm::angleAxis(deltaY, glm::vec3(1.0f, 0.0f, 0.0f));

            orientation = glm::normalize(orientation * qX * qY);
        }
        lastMouseX = xpos;
        lastMouseY = ypos;
    }

    void zoom(float offset) {
        radius = std::clamp(radius - offset * zoomSpeed, 1.0f, 1000.0f);
    }

    void toggleProjection() {
        isOrthographic = ! isOrthographic;
    }

    glm::vec3 getPosition() const {
        return target + (orientation * glm::vec3(0.0f, 0.0f, radius));
    }

    glm::mat4 getViewMatrix() const {
        glm::vec3 up = orientation * glm::vec3(0.0f, 1.0f, 0.0f);
        return glm::lookAt(getPosition(), target, up);
    }

    glm::mat4 getProjectionMatrix() const {
        if (!isOrthographic)
            return glm::perspective(glm::radians(fov), 640.0f / 480.0f, nearPlane, farPlane);

        GLfloat orthoHeight = radius * std::tan(glm::radians(fov) * 0.5f);
        GLfloat orthoWidth = orthoHeight * (640.0f / 480.0f);
        return glm::ortho(-orthoWidth, orthoWidth, -orthoHeight, orthoHeight, -farPlane, farPlane);
    }
};

#endif
