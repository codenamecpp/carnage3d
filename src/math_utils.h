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