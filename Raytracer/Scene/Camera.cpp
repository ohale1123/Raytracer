#include "Camera.hpp"

#include <algorithm>
#include <numbers>
#include <iostream>

namespace Raytracer {
    Camera::Camera(float aspectRatio) : forward(0.0f, 0.0f, 1.0f), right(1.0f, 0.0f, 0.0f), up(0.0f, 1.0f, 0.0f), pitch(0.5f * std::numbers::pi_v<float>), yaw(0.5f * std::numbers::pi_v<float>), oldPos(0.5f, 0.5f) {
        data.aspectRatio = aspectRatio;
        
        data.cameraMatrix = {
            right.x, up.x, forward.x, 0.0f,
            right.y, up.y, forward.y, 0.0f,
            right.z, up.z, forward.z, 0.0f,
            0.0f   , 0.0f, 0.0f     , 1.0f
        };
        
        data.position.z = -5.0f;
    }

    void Camera::move(const Vector3& displacement) {
        moveInX(displacement.x);
        moveInY(displacement.y);
        moveInZ(displacement.z);
    }
    
    void Camera::rotate(const Vector2& mousePosition) {
        auto rotationSpeed = std::numbers::pi_v<float>; //a 180 degree rotation when the mouse is on the edge of the screen
        
        pitch += rotationSpeed * (mousePosition.y - oldPos.y);
        yaw += rotationSpeed * (mousePosition.x - oldPos.x);
        
        oldPos = mousePosition;
    }

    void Camera::update() {
        forward.x = -cos(yaw) * sin(pitch);
        forward.y = cos(pitch);
        forward.z = sin(yaw) * sin(pitch);
        
        right.x = sin(yaw);
        right.z = cos(yaw);
        
        up.x = cos(yaw) * cos(pitch);
        up.y = sin(pitch);
        up.z = -sin(yaw) * cos(pitch);
        
        data.cameraMatrix = {
            right.x, up.x, forward.x, 0.0f,
            right.y, up.y, forward.y, 0.0f,
            right.z, up.z, forward.z, 0.0f,
            0.0f   , 0.0f, 0.0f     , 1.0f
        };
    }

    void Camera::setAspectRatio(const iVector2& screenSize) {
        data.aspectRatio = (float)screenSize.x / (float)screenSize.y;
    }
}
