#pragma once

#ifndef FLT_EPSILON
    #define FLT_EPSILON 0.0000001f
#endif

namespace cxx
{
    // get next power of two value
    inline unsigned int get_next_pot(unsigned int value)
    {
        if (value > 0)
        {
            --value;
            value |= value >> 1;
            value |= value >> 2;
            value |= value >> 4;
            value |= value >> 8;
            value |= value >> 16;
            ++value;
        }
        return value;
    }

    // test is number even or odd
    inline bool is_even(unsigned int value) { return (value % 2) == 0; }

    // wrap angle to [-180..180)
    // degrees
    inline float wrap_angle_neg_180(float angleDegrees)
    {
        return glm::mod(angleDegrees + 180.0f, 360.0f) - 180.0f;
    }

    // round up value
    inline unsigned int round_up_to(unsigned int value, unsigned int pad)
    {
        if (pad > 0 && (value % pad))
        {
            const unsigned int value_to_add = pad - (value % pad);
            return value + value_to_add;
        }
        return value;
    }

    inline unsigned int align_up(unsigned int value, unsigned int alignment)
    {
        if (alignment > 0)
        {
            value = ((value) + (alignment - 1)) & ~(alignment - 1);
        }
        return value;
    }

    // loops the value within range [0, 1]
    inline float repeat(float value, float length)
    {
        return value - glm::floor(value / length) * length;
    }

    // test whether rotated box overlaps axis aligned box
    // @param corners: Corners of rotated box, clockwise
    // @param boxExtents: Half size of axis aligned box, can be 0 on one axis
    inline bool is_box_overlapping(const glm::vec2 (&corners)[4], const glm::vec2& boxCenter, const glm::vec2& boxExtents)
    {
        // axes of aligned box
        glm::vec2 cornersMin = corners[0];
        glm::vec2 cornersMax = corners[0];
        for (int icorner = 1; icorner < 4; ++icorner)
        {
            cornersMin = glm::min(cornersMin, corners[icorner]);
            cornersMax = glm::max(cornersMax, corners[icorner]);
        }

        const glm::vec2 boxMin = boxCenter - boxExtents;
        const glm::vec2 boxMax = boxCenter + boxExtents;
        if ((cornersMin.x > boxMax.x) || (cornersMin.y > boxMax.y) || (cornersMax.x < boxMin.x) || (cornersMax.y < boxMin.y))
            return false;

        // axes of rotated box
        for (int iaxis = 0; iaxis < 2; ++iaxis)
        {
            const glm::vec2 axis = corners[iaxis + 1] - corners[iaxis];
            const float cornersStart = glm::dot(corners[iaxis], axis);
            const float cornersEnd = glm::dot(corners[iaxis + 1], axis);
            const float boxCenterDistance = glm::dot(boxCenter, axis);
            const float boxRadius = fabsf(axis.x) * boxExtents.x + fabsf(axis.y) * boxExtents.y;
            if ((boxCenterDistance - boxRadius > cornersEnd) || (boxCenterDistance + boxRadius < cornersStart))
                return false;
        }
        return true;
    }

    // floats comparsion
    inline bool equals(float lhs, float rhs)
    {
        return fabsf(lhs - rhs) < FLT_EPSILON;
    }

    inline bool equals_zero(float value)
    {
        return fabsf(value) < FLT_EPSILON;
    }

    template <class T>
    inline T damp(const T& current, const T& target, float smoothing, float dt)
    {
        return glm::lerp(current, target, 1.0f - std::exp(-smoothing * dt));
    }

} // namespace cxx