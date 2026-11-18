#pragma once

#include "Vector.hpp"

#include <iostream>
#include <initializer_list>

namespace Raytracer {
    namespace Internal {
        template<typename T, size_t Rows, size_t Columns>
        struct Matrix {
            typedef Matrix<T, Rows, Columns> Matrix_t;
            
            Matrix() {
                for (size_t i = 0; i < Rows * Columns; i++) {
                    elements[i] = 0;
                }
            }
            
            Matrix(T value) {
                for (size_t i = 0; i < Rows; i++) {
                    for (size_t j = 0; j < Columns; j++) {
                        at(i, j) = i == j ? value : 0;
                    }
                }
            }
            
            Matrix(std::initializer_list<T> elementsList) {
                auto iterator = elementsList.begin();
                
                if (elementsList.size() != Rows * Columns) {
                    throw std::runtime_error("Invalid initialisation");
                }
                
                for (size_t i = 0; i < Rows; i++) {
                    for (size_t j = 0; j < Columns; j++) {
                        at(i, j) = *iterator++;
                    }
                }
            }
            
            T& at(size_t i, size_t j) {
                return elements[i + j * Rows];
            }
            
            T at(size_t i, size_t j) const {
                return elements[i + j * Rows];
            }
            
            //[] can't have 2 or more arguments
            T& operator()(size_t i, size_t j) {
                return at(i, j);
            }
            
            T operator()(size_t i, size_t j) const {
                return at(i, j);
            }
            
            template<size_t Rows2, size_t Columns2>
            friend Matrix<T, Rows, Columns2> operator*(const Matrix_t& matrix, const Matrix<T, Rows2, Columns2>& other) {
                Matrix<T, Rows, Columns2> mat;
                
                static_assert(Columns == Rows2, "Cannot multiply the matrices together");
   
                for (size_t i = 0; i < Rows; i++) {
                    for (size_t j = 0; j < Columns2; j++) {
                        mat(i, j) = 0;
                        for (size_t k = 0; k < Rows2; k++) {
                            mat(i, j) += matrix(i, k) * other(k, j);
                        }
                    }
                }
                
                return mat;
            }
            
            Vector2<T> operator*(const Vector2<T>& other) {
                static_assert(Columns == 2, "Cannot multiply matrix of incorrect size by a 2D vector");
                
                Vector2<T> vector;
                
                for (size_t i = 0; i < Rows; i++) {
                    vector.x += at(i, 0) * other.x;
                    vector.y += at(i, 1) * other.y;
                }
                
                return vector;
            }
            
            Vector3<T> operator*(const Vector3<T>& other) {
                static_assert(Columns == 3, "Cannot multiply matrix of incorrect size by a 3D vector");
                
                Vector3<T> vector;
                
                for (size_t i = 0; i < Rows; i++) {
                    vector.x += at(i, 0) * other.x;
                    vector.y += at(i, 1) * other.y;
                    vector.z += at(i, 2) * other.z;
                }
                
                return vector;
            }
            
            Vector4<T> operator*(const Vector4<T>& other) {
                static_assert(Columns == 4, "Cannot multiply matrix of incorrect size by a 4D vector");
                
                Vector4<T> vector;
                
                for (size_t i = 0; i < Rows; i++) {
                    vector.x += at(i, 0) * other.x;
                    vector.y += at(i, 1) * other.y;
                    vector.z += at(i, 2) * other.z;
                    vector.w += at(i, 3) * other.w;
                }
                
                return vector;
            }
            
            friend Matrix_t operator*(const Matrix_t& matrix, T other) {
                Matrix_t mat;
                
                for (size_t i = 0; i < Rows * Columns; i++) {
                    mat.elements[i] = matrix.elements[i] * other;
                }
                
                return mat;
            }
            
            friend Matrix_t operator/(const Matrix_t& matrix, T other) {
                Matrix_t mat;
                
                for (size_t i = 0; i < Rows * Columns; i++) {
                    mat.elements[i] = matrix.elements[i] * other;
                }
                
                return mat;
            }
            
            friend Matrix_t operator+(const Matrix_t& matrix, const Matrix_t& other) {
                Matrix_t mat;
                
                for (size_t i = 0; i < Rows * Columns; i++) {
                    mat.elements[i] = matrix.elements[i] + other.elements[i];
                }
                
                return mat;
            }
            
            friend Matrix_t operator-(const Matrix_t& matrix, const Matrix_t& other) {
                Matrix_t mat;
                
                for (size_t i = 0; i < Rows * Columns; i++) {
                    mat.elements[i] = matrix.elements[i] - other.elements[i];
                }
                
                return mat;
            }
            
            friend Matrix_t operator+=(const Matrix_t& matrix, const Matrix_t& other) {
                matrix = matrix + other;
                
                return matrix;
            }
            
            friend Matrix_t operator-=(const Matrix_t& matrix, const Matrix_t& other) {
                matrix = matrix - other;
                
                return matrix;
            }
            
            friend Matrix_t operator*=(const Matrix_t& matrix, T other) {
                matrix = matrix * other;
                
                return matrix;
            }
            
            friend Matrix_t operator/=(const Matrix_t& matrix, T other) {
                matrix = matrix / other;
                
                return matrix;
            }
            
            friend Matrix_t operator*=(const Matrix_t& matrix, const Matrix_t& other) {
                matrix = matrix * other;
                
                return matrix;
            }
            
            static size_t getRows() { return Rows; }
            static size_t getColumns() { return Columns; }
            
            T elements[Rows * Columns];
        };
    }

    template<size_t Width, size_t Height>
    using Matrix = Internal::Matrix<float, Width, Height>;

    template<size_t Width, size_t Height>
    using iMatrix = Internal::Matrix<int, Width, Height>;

    typedef Internal::Matrix<float, 2, 2> Matrix2x2;
    typedef Internal::Matrix<int, 2, 2> iMatrix2x2;

    typedef Internal::Matrix<float, 3, 3> Matrix3x3;
    typedef Internal::Matrix<int, 3, 3> iMatrix3x3;

    typedef Internal::Matrix<float, 4, 4> Matrix4x4;
    typedef Internal::Matrix<int, 4, 4> iMatrix4x4;
}
