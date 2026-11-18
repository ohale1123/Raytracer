#include "Transform.hpp"

#include "Maths.hpp"

namespace Raytracer {
    Matrix4x4 Transform::calculateScaleMatrix() const {
        return Matrix4x4 {
            scale.x, 0.0f   , 0.0f   , 0.0f,
            0.0f   , scale.y, 0.0f   , 0.0f,
            0.0f   , 0.0f   , scale.z, 0.0f,
            0.0f   , 0.0f   , 0.0f   , 1.0f
        };
    }

    Matrix4x4 Transform::calculatePositionMatrix() const {
        return Matrix4x4 {
            1.0f, 0.0f, 0.0f, position.x,
            0.0f, 1.0f, 0.0f, position.y,
            0.0f, 0.0f, 1.0f, position.z,
            0.0f, 0.0f, 0.0f, 1.0f
        };
    }

    Matrix4x4 Transform::calculateRotationMatrix() const {
        auto yaw = Maths::toRadians(rotation.x);
        auto pitch = Maths::toRadians(rotation.y);
        auto roll = Maths::toRadians(rotation.z);
        
        auto xRotation = Matrix4x4 {
            1.0f, 0.0f      , 0.0f       , 0.0f,
            0.0f, cos(pitch), -sin(pitch), 0.0f,
            0.0f, sin(pitch), cos(pitch) , 0.0f,
            0.0f, 0.0f      , 0.0f       , 1.0f
        };
        
        auto yRotation = Matrix4x4 {
            cos(yaw) , 0.0f, sin(yaw), 0.0f,
            0.0f     , 1.0f, 0.0f    , 0.0f,
            -sin(yaw), 0.0f, cos(yaw), 0.0f,
            0.0f     , 0.0f, 0.0f    , 1.0f
        };
        
        auto zRotation = Matrix4x4 {
            cos(roll) , sin(roll), 0.0f, 0.0f,
            -sin(roll), cos(roll), 0.0f, 0.0f,
            0.0f      , 0.0f     , 1.0f, 0.0f,
            0.0f      , 0.0f     , 0.0f, 1.0f
        };
        
        return zRotation * yRotation * xRotation;
    }

    Matrix4x4 Transform::calculateScaleMatrixInverse() const {
        return Matrix4x4 {
            1.0f / scale.x, 0.0f          , 0.0f          , 0.0f,
            0.0f          , 1.0f / scale.y, 0.0f          , 0.0f,
            0.0f          , 0.0f          , 1.0f / scale.z, 0.0f,
            0.0f          , 0.0f          , 0.0f          , 1.0f
        };
    }

    Matrix4x4 Transform::calculatePositionMatrixInverse() const {
        return Matrix4x4 {
            1.0f, 0.0f, 0.0f, -position.x,
            0.0f, 1.0f, 0.0f, -position.y,
            0.0f, 0.0f, 1.0f, -position.z,
            0.0f, 0.0f, 0.0f, 1.0f
        };
    }

    Matrix4x4 Transform::calculateRotationMatrixInverse() const {
        auto yaw = -Maths::toRadians(rotation.x);
        auto pitch = -Maths::toRadians(rotation.y);
        auto roll = -Maths::toRadians(rotation.z);
        
        auto xRotation = Matrix4x4 {
            1.0f, 0.0f      , 0.0f       , 0.0f,
            0.0f, cos(pitch), -sin(pitch), 0.0f,
            0.0f, sin(pitch), cos(pitch) , 0.0f,
            0.0f, 0.0f      , 0.0f       , 1.0f
        };
        
        auto yRotation = Matrix4x4 {
            cos(yaw) , 0.0f, sin(yaw), 0.0f,
            0.0f     , 1.0f, 0.0f    , 0.0f,
            -sin(yaw), 0.0f, cos(yaw), 0.0f,
            0.0f     , 0.0f, 0.0f    , 1.0f
        };
        
        auto zRotation = Matrix4x4 {
            cos(roll) , sin(roll), 0.0f, 0.0f,
            -sin(roll), cos(roll), 0.0f, 0.0f,
            0.0f      , 0.0f     , 1.0f, 0.0f,
            0.0f      , 0.0f     , 0.0f, 1.0f
        };
        
        return xRotation * yRotation * zRotation;
    }
}
