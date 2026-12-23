#include "Camera.hpp"

namespace gps {

    //Camera constructor
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        //TODO
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;
        this->cameraUpDirection = cameraUp;
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, this->cameraUpDirection));
        
    }

    //return the view matrix, using the glm::lookAt() function
    glm::mat4 Camera::getViewMatrix() {
        //TODO

        return glm::lookAt(cameraPosition, cameraTarget, this->cameraUpDirection);
    }

    //update the camera internal parameters following a camera move event
    void Camera::move(MOVE_DIRECTION direction, float speed) {
        //TODO
        switch (direction) {
        case MOVE_FORWARD:
            cameraPosition += cameraFrontDirection * speed;
            break;
        case MOVE_BACKWARD:
            cameraPosition -= cameraFrontDirection * speed;
            break;
        case MOVE_RIGHT:
            cameraPosition += cameraRightDirection * speed;
            break;
        case MOVE_LEFT:
            cameraPosition -= cameraRightDirection * speed;
            break;
        }
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    //update the camera internal parameters following a camera rotate event
    //yaw - camera rotation around the y axis
    //pitch - camera rotation around the x axis
    void Camera::rotate(float pitch, float yaw) {
        //TODO
        //recover the current angles from the front direction
        float currentPitch = glm::degrees(glm::asin(glm::clamp(cameraFrontDirection.y, -1.0f, 1.0f)));
        float currentYaw = glm::degrees(glm::atan(cameraFrontDirection.z, cameraFrontDirection.x));

        //limit the pitch so the camera cannot flip over at the vertical
        float newPitch = glm::clamp(currentPitch + pitch, -89.0f, 89.0f);
        float newYaw = currentYaw + yaw;

        //rebuild the front direction from the new angles (spherical coordinates)
        glm::vec3 front;
        front.x = glm::cos(glm::radians(newYaw)) * glm::cos(glm::radians(newPitch));
        front.y = glm::sin(glm::radians(newPitch));
        front.z = glm::sin(glm::radians(newYaw)) * glm::cos(glm::radians(newPitch));

        cameraFrontDirection = glm::normalize(front);
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        cameraUpDirection = glm::cross(cameraRightDirection, cameraFrontDirection);
        cameraTarget = cameraPosition + cameraFrontDirection;
    }
    void Camera::setLookAt(glm::vec3 position, glm::vec3 target) {
        cameraPosition = position;
        cameraFrontDirection = glm::normalize(target - position);
        // aceleasi reguli ca in rotate(): right paralel cu solul, up perpendicular pe amandoua
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        cameraUpDirection = glm::cross(cameraRightDirection, cameraFrontDirection);
        cameraTarget = cameraPosition + cameraFrontDirection;
    }
    glm::vec3 Camera::getPosition() {
        return cameraPosition;
    }

    void Camera::setPosition(glm::vec3 position) {
        cameraPosition = position;
        cameraTarget = cameraPosition + cameraFrontDirection;
    }
}


