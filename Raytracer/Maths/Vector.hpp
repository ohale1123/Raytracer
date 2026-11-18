#pragma once

#include <math.h>
#include <algorithm>

#include <string>

namespace Raytracer {
    namespace Internal {
        template <typename T>
        struct Vector2 {
            Vector2() : x(0), y(0) {}
            Vector2(T value) : x(value), y(value) {}
            Vector2(T x, T y) : x(x), y(y) {}
            
            friend Vector2<T> operator+(const Vector2<T>& vector, const Vector2<T>& other) {
                return Vector2<T>(vector.x + other.x, vector.y + other.y);
            }
            
            friend Vector2<T> operator-(const Vector2<T>& vector, const Vector2<T>& other) {
                return Vector2<T>(vector.x - other.x, vector.y - other.y);
            }
            
            friend Vector2<T> operator*(const Vector2<T>& vector, T other) {
                return Vector2<T>(vector.x * other, vector.y * other);
            }
            
            friend Vector2<T> operator/(const Vector2<T>& vector, T other) {
                return Vector2<T>(vector.x / other, vector.y / other);
            }
            
            friend Vector2<T>& operator+=(Vector2<T>& vector, const Vector2<T>& other) {
                vector.x += other.x;
                vector.y += other.y;
                
                return vector;
            }
            
            friend Vector2<T>& operator-=(Vector2<T>& vector, const Vector2<T>& other) {
                vector.x -= other.x;
                vector.y -= other.y;
                
                return vector;
            }
            
            friend Vector2<T>& operator*=(Vector2<T>& vector, T other) {
                vector.x *= other;
                vector.y *= other;
                
                return vector;
            }
            
            friend Vector2<T>& operator/=(Vector2<T>& vector, T other) {
                vector.x /= other;
                vector.y /= other;
                
                return vector;
            }
            
            friend bool operator==(const Vector2<T>& vector, const Vector2<T>& other) {
                return vector.x == other.x && vector.y == other.y;
            }
            
            friend bool operator!=(const Vector2<T>& vector, const Vector2<T>& other) {
                return vector.x == other.x && vector.y == other.y;
            }
            
            float magnitude() const {
                return sqrt((x * x) + (y * y));
            }
            
            //Makes the vector have a magnitude of 1 while preserving its direction
            Vector2<T> normalised() const {
                float magnitude_ = magnitude();
                return Vector2<T> (x / magnitude_, y / magnitude_);
            }
            
            static T dotProduct(const Vector2<T>& vector, const Vector2<T>& other) {
                return vector.x * other.x + vector.y * other.y;
            }
            
            static Vector2<T> min(const Vector2<T>& a, const Vector2<T>& b) {
                return Vector2<T>(std::min(a.x, b.x), std::min(a.y, b.y));
            }
            
            static Vector2<T> max(const Vector2<T>& a, const Vector2<T>& b) {
                return Vector2<T>(std::max(a.x, b.x), std::max(a.y, b.y));
            }
            
            T& operator [](size_t i) {
                switch (i) {
                    case 0:
                        return x;
                    case 1:
                        return y;
                    default:
                        throw std::runtime_error("Invalid index: " + std::to_string(i));
                }
            }
            
            const T& operator [](size_t i) const {
                switch (i) {
                    case 0:
                        return x;
                    case 1:
                        return y;
                    default:
                        throw std::runtime_error("Invalid index: " + std::to_string(i));
                }
            }
            
            //The user can refer each value as a coordinate, colour or uv coordinate
            union { T x, r, u; };
            union { T y, g, v; };
        };
    
        template <typename T>
        struct Vector3 {
            Vector3() : x(0), y(0), z(0) {}
            Vector3(T value) : x(value), y(value), z(value) {}
            Vector3(T x, T y, T z) : x(x), y(y), z(z) {}
            
            friend Vector3<T> operator+(const Vector3<T>& vector, const Vector3<T>& other) {
                return Vector3<T>(vector.x + other.x, vector.y + other.y, vector.z + other.z);
            }
            
            friend Vector3<T> operator-(const Vector3<T>& vector, const Vector3<T>& other) {
                return Vector3<T>(vector.x - other.x, vector.y - other.y, vector.z - other.z);
            }
            
            friend Vector3<T> operator*(const Vector3<T>& vector, T other) {
                return Vector3<T>(vector.x * other, vector.y * other, vector.z * other);
            }
            
            friend Vector3<T> operator/(const Vector3<T>& vector, T other) {
                return Vector3<T>(vector.x / other, vector.y / other, vector.z / other);
            }
            
            friend Vector3<T>& operator+=(Vector3<T>& vector, const Vector3<T>& other) {
                vector.x += other.x;
                vector.y += other.y;
                vector.z += other.z;
                
                return vector;
            }
            
            friend Vector3<T>& operator-=(Vector3<T>& vector, const Vector3<T>& other) {
                vector.x -= other.x;
                vector.y -= other.y;
                vector.z -= other.z;
                
                return vector;
            }
            
            friend Vector3<T>& operator*=(Vector3<T>& vector, T other) {
                vector.x *= other;
                vector.y *= other;
                vector.z *= other;
                
                return vector;
            }
            
            friend Vector3<T>& operator/=(Vector3<T>& vector, T other) {
                vector.x /= other;
                vector.y /= other;
                vector.z /= other;
                
                return vector;
            }
            
            friend bool operator==(const Vector3<T>& vector, const Vector3<T>& other) {
                return vector.x == other.x && vector.y == other.y && vector.z == other.z;
            }
            
            friend bool operator!=(const Vector3<T>& vector, const Vector3<T>& other) {
                return vector.x == other.x && vector.y == other.y && vector.z == other.z;
            }
            
            float magnitude() const {
                return sqrt((x * x) + (y * y) + (z * z));
            }
            
            Vector3<T> normalised() const {
                float magnitude_ = magnitude();
                return Vector3<T> (x / magnitude_, y / magnitude_, z / magnitude_);
            }
            
            static T dotProduct(const Vector3<T>& vector, const Vector3<T>& other) {
                return vector.x * other.x + vector.y * other.y + vector.z * other.z;
            }
            
            static Vector3<T> crossProduct(const Vector3<T>& vector, const Vector3<T>& other) {
                return Vector3<T>(vector.y * other.z - vector.z * other.y, -(vector.x * other.z - vector.z * other.x), vector.x * other.y - vector.y * other.x);
            }
            
            static Vector3<T> min(const Vector3<T>& a, const Vector3<T>& b) {
                return Vector3<T>(std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z));
            }
            
            static Vector3<T> max(const Vector3<T>& a, const Vector3<T>& b) {
                return Vector3<T>(std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z));
            }
            
            T& operator [](size_t i) {
                switch (i) {
                    case 0:
                        return x;
                    case 1:
                        return y;
                    case 2:
                        return z;
                    default:
                        throw std::runtime_error("Invalid index: " + std::to_string(i));
                }
            }
            
            const T& operator [](size_t i) const {
                switch (i) {
                    case 0:
                        return x;
                    case 1:
                        return y;
                    case 2:
                        return z;
                    default:
                        throw std::runtime_error("Invalid index: " + std::to_string(i));
                }
            }
            
            union { T x, r, u; };
            union { T y, g, v; };
            union { T z, b, w; };
        };
    
        template <typename T>
        struct Vector4 {
            Vector4() : x(0), y(0), z(0), w(0) {}
            Vector4(T value) : x(value), y(value), z(value), w(value) {}
            Vector4(T x, T y, T z, T w) : x(x), y(y), z(z), w(w) {}
            
            friend Vector4<T> operator+(const Vector4<T>& vector, const Vector4<T>& other) {
                return Vector4<T>(vector.x + other.x, vector.y + other.y, vector.z + other.z, vector.w + other.w);
            }
            
            friend Vector4<T> operator-(const Vector4<T>& vector, const Vector4<T>& other) {
                return Vector2<T>(vector.x - other.x, vector.y - other.y, vector.z - other.z. vector.w - other.w);
            }
            
            friend Vector4<T> operator*(const Vector4<T>& vector, T other) {
                return Vector4<T>(vector.x * other, vector.y * other, vector.z * other, vector.w * other);
            }
            
            friend Vector4<T> operator/(const Vector4<T>& vector, T other) {
                return Vector4<T>(vector.x / other, vector.y / other, vector.z / other, vector.w / other);
            }
            
            friend Vector4<T>& operator+=(const Vector4<T>& vector, const Vector4<T>& other) {
                vector.x + other.x;
                vector.y + other.y;
                vector.z + other.z;
                vector.w + other.w;
                
                return vector;
            }
            
            friend Vector4<T>& operator-=(const Vector4<T>& vector, const Vector4<T>& other) {
                vector.x - other.x;
                vector.y - other.y;
                vector.z - other.z;
                vector.w - other.w;
                
                return vector;
            }
            
            friend Vector4<T>& operator*=(const Vector4<T>& vector, T other) {
                vector.x * other;
                vector.y * other;
                vector.z * other;
                vector.w * other;
                
                return vector;
            }
            
            friend Vector4<T>& operator/=(const Vector4<T>& vector, T other) {
                vector.x / other;
                vector.y / other;
                vector.z / other;
                vector.w / other;
                
                return vector;
            }
            
            friend bool operator==(const Vector4<T>& vector, const Vector4<T>& other) {
                return vector.x == other.x && vector.y == other.y && vector.z == other.z && vector.w == other.w;
            }
            
            friend bool operator!=(const Vector4<T>& vector, const Vector4<T>& other) {
                return vector.x == other.x && vector.y == other.y && vector.z == other.z && vector.w == other.w;
            }
            
            float magnitude() const {
                return sqrt((x * x) + (y * y) + (z * z) + (w * w));
            }
            
            Vector4<T> normalised() const {
                float magnitude_ = magnitude();
                return Vector4<T> (x / magnitude_, y / magnitude_, z / magnitude_, w / magnitude_);
            }
            
            T dotProduct(const Vector4<T>& vector, const Vector4<T>& other) {
                return vector.x * other.x + vector.y * other.y + vector.z * other.z + vector.w * other.w;
            }
            
            static Vector4<T> min(const Vector4<T>& a, const Vector4<T>& b) {
                return Vector4<T>(std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z), std::min(a.w, b.w));
            }
            
            static Vector4<T> max(const Vector4<T>& a, const Vector4<T>& b) {
                return Vector4<T>(std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z), std::max(a.w, b.w));
            }
            
            T& operator [](size_t i) {
                switch (i) {
                    case 0:
                        return x;
                    case 1:
                        return y;
                    case 2:
                        return z;
                    case 3:
                        return w;
                    default:
                        throw std::runtime_error("Invalid index: " + std::to_string(i));
                }
            }
            
            const T& operator [](size_t i) const {
                switch (i) {
                    case 0:
                        return x;
                    case 1:
                        return y;
                    case 2:
                        return z;
                    case 3:
                        return w;
                    default:
                        throw std::runtime_error("Invalid index: " + std::to_string(i));
                }
            }
            
            union { T x, r; };
            union { T y, g; };
            union { T z, b; };
            union { T w, a; };
        };
    }

    typedef Internal::Vector2<float> Vector2;
    typedef Internal::Vector3<float> Vector3;
    typedef Internal::Vector4<float> Vector4;

    typedef Internal::Vector2<int> iVector2;
    typedef Internal::Vector3<int> iVector3;
    typedef Internal::Vector4<int> iVector4;
}
