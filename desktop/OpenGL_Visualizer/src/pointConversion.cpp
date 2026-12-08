// PointConversion.cpp
#include "PointConversion.h"
#include <cmath>

glm::vec3 frameToPoint(const Frame& f)
{
    const float r    = static_cast<float>(f.distance);
    const float pan  = glm::radians(static_cast<int16_t>(f.pan)  / 100.0f);
    const float tilt = glm::radians(static_cast<int16_t>(f.tilt) / 100.0f - 90.0f);
    const float c = std::cos(tilt);
    return { r * c * std::cos(pan), r * std::sin(tilt), r * c * std::sin(pan) };
}