#pragma once

#include "Vector.hpp"
#include "Matrix.hpp"

namespace Raytracer {
    struct Transform {
        Transform() = default;
        Transform(const Vector3& position, const Vector3& rotation = Vector3(), const Vector3& scale = Vector3(1.0f)) : position(position), rotation(rotation), scale(scale) {}
        
        Matrix4x4 calculateMatrix() const { return calculatePositionMatrix() * calculateRotationMatrix() * calculateScaleMatrix(); }
        Matrix4x4 calculateMatrixInverse() const { return calculateScaleMatrixInverse() * calculateRotationMatrixInverse() * calculatePositionMatrixInverse(); }
        
        Vector3 position;
        Vector3 rotation;
        Vector3 scale = Vector3(1.0f);
        
        Matrix4x4 matrix;
        Matrix4x4 matrixInverse;
        
    private:
        Matrix4x4 calculateScaleMatrix() const;
        Matrix4x4 calculatePositionMatrix() const;
        Matrix4x4 calculateRotationMatrix() const;
        
        Matrix4x4 calculateScaleMatrixInverse() const;
        Matrix4x4 calculatePositionMatrixInverse() const;
        Matrix4x4 calculateRotationMatrixInverse() const;
    };
}
