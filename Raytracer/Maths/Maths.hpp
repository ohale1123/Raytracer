#pragma once

#include <numbers>

namespace Raytracer {
    namespace Maths {
        inline float toRadians(float degrees) {
            return degrees / 180 * std::numbers::pi_v<float>;
        }

        inline float toDegrees(float radians) {
            return radians / std::numbers::pi_v<float> * 180;
        }
    }
}
