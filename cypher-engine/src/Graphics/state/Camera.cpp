#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

namespace Graphics {

Camera::Camera(std::pair<float, float>& resolution)
{
    // Setting screen aspect ratio
    AspectRatio = resolution.first / resolution.second;
    updateDirection();
}

float Camera::getZoom() { return zoom; }

void Camera::setZoom(float newZoom) { zoom = newZoom; }

void Camera::processMousePosition(double xoffset, double yoffset,
    bool constrainPitch)
{
    // Modulate offset impact
    xoffset *= MouseSensitivity;
    yoffset *= MouseSensitivity;

    yaw += xoffset;
    pitch += yoffset;

    // Prevent axis flipping
    if (constrainPitch) {
        if (pitch > 89.0f) {
            pitch = 89.0f;
        }

        else if (pitch < -89.0f) {
            pitch = -89.0f;
        }
    }
    // Updates camera direction vector
    updateDirection();
}

void Camera::updateDirection()
{
    Direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    Direction.y = sin(glm::radians(pitch));
    Direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    CameraFront = glm::normalize(Direction);

    CameraRight = glm::normalize(glm::cross(CameraFront, WorldUp));
    CameraUp = glm::normalize(glm::cross(CameraRight, CameraFront));
}

void Camera::resetPosition()
{
    Position = glm::vec3(0.0f, 0.0f, 3.0f);
}

bool Camera::isFirstMouse() { return firstMouse; }

void Camera::startMouse() { firstMouse = false; }

glm::vec3 Camera::getDirection() { return CameraFront; }

glm::mat4 Camera::getViewMatrix()
{
    return glm::lookAt(Position, Position + CameraFront, CameraUp);
}

glm::mat4 Camera::getProjectionMatrix()
{
    return glm::perspective(glm::radians(zoom), AspectRatio, 0.1f, 100.0f);
}

void Camera::setCameraPos(glm::vec3 position) { Position = position; }

void Camera::processKeyboard(Graphics::Direction keyPressed,
    float deltaTime)
{
    Velocity = MovementSpeed * deltaTime;
    float currentHeight;

    switch (keyPressed) {
        // FORWARDS
    case FORWARDS:
        currentHeight = Position.y;
        Position += Velocity * CameraFront;
        Position.y = currentHeight;
        break;

        // LEFT
    case LEFT:
        Position -= Velocity * CameraRight;
        break;

        // BACKWARDS
    case BACKWARDS:
        currentHeight = Position.y;
        Position -= Velocity * CameraFront;
        Position.y = currentHeight;
        break;

        // RIGHT
    case RIGHT:
        Position += Velocity * CameraRight;
        break;

        // UP
    case UP:
        Position += glm::vec3(0, CameraUp.y * Velocity, 0);
        break;

        // DOWN
    case DOWN:
        Position -= glm::vec3(0, CameraUp.y * Velocity, 0);
        break;
    }
}

void Camera::processMouseScroll(float yoffset)
{
    zoom -= (float)yoffset;

    if (zoom < 1.0f)
        zoom = 1.0f;

    if (zoom > 45.0f)
        zoom = 45.0f;
}

void Camera::disableCamera() { CAMERA_ENABLED = false; }

void Camera::enableCamera() { CAMERA_ENABLED = true; }

bool Camera::getCameraStatus() { return CAMERA_ENABLED; }

void Camera::setAspectRatio(float ratio) { AspectRatio = ratio; }

void Camera::setCameraFront(glm::vec3 direction)
{
    CameraFront = direction;
}

} // namespace Graphics