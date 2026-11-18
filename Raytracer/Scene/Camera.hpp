#pragma once

#include "../Maths/Vector.hpp"
#include "../Maths/Matrix.hpp"

namespace Raytracer {
    struct alignas(64) CameraData {
        Matrix4x4 cameraMatrix;
        alignas(16) Vector3 position;
        float aspectRatio;
    };

    class Camera {
    public:
        Camera(float aspectRatio = 1.0f);
        ~Camera() = default;
        
        void moveInX(float dx) { data.position += right * dx; }
        void moveInY(float dy) { data.position += up * dy; }
        void moveInZ(float dz) { data.position += forward * dz; }
        
        void move(const Vector3& displacement);
        
        void setPosition(const Vector3& newPosition) { data.position = newPosition; }
        
        //Mouse position must converted into a vector with values between -1 and 1
        void rotate(const Vector2& mousePosition);
        
        void update();
        
        bool enabledRotation() const { return shouldRotate; }
        
        void setMousePosition(const Vector2& position) { oldPos = position; }
        void setAspectRatio(float aspectRatio_) { data.aspectRatio = aspectRatio_; }
        void setAspectRatio(const iVector2& screenSize);
        
        const CameraData& getData() const { return data; }
        
        const Vector3& getForwardVector() const { return forward; }
        const Vector3& getUpVector() const { return up; }
        const Vector3& getRightVector() const { return right; }
        
        const Vector3& getPosition() const { return data.position; }
        const Matrix4x4& getViewMatrix() const { return data.cameraMatrix; }
        
    private:
        CameraData data;
        
        Vector3 forward;
        Vector3 right;
        Vector3 up;
        
        Vector2 oldPos;
        
        float pitch;
        float yaw;
        
        bool shouldRotate = false;
        
        friend class SceneEventLayer;
    };
}
