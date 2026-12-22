#pragma once

#include "GameDefs.h"
#include "PhysicsDefs.h"

class Convert
{
public:
    // Convert map units to meters
    static float MapUnitsToMeters(float units) { return (units * METERS_PER_MAP_UNIT); }

    // Convert meters to map units
    static float MetersToMapUnits(float units) { return (units / METERS_PER_MAP_UNIT); }

    // Convert map units to meters
    static glm::vec2 MapUnitsToMeters(const glm::vec2& units) 
    {  
        return {
            MapUnitsToMeters(units.x),
            MapUnitsToMeters(units.y)
        };
    }
    static glm::vec3 MapUnitsToMeters(const glm::vec3& units) 
    {  
        return {
            MapUnitsToMeters(units.x),
            MapUnitsToMeters(units.y),
            MapUnitsToMeters(units.z)
        };
    }
    // Get center of map block in meters, block is x, y and layer
    static glm::vec3 MapBlockToMeters(const glm::ivec3& mapBlock)
    {
        return MapUnitsToMeters(glm::vec3(mapBlock.x + 0.5f, mapBlock.z, mapBlock.y + 0.5f));
    }
    // Convert meters to map units
    static glm::vec2 MetersToMapUnits(const glm::vec2& units) 
    {  
        return {
            MetersToMapUnits(units.x),
            MetersToMapUnits(units.y)
        };
    }
    static glm::vec3 MetersToMapUnits(const glm::vec3& units) 
    {  
        return {
            MetersToMapUnits(units.x),
            MetersToMapUnits(units.y + 0.5f), // extra offset for height to get things work
            MetersToMapUnits(units.z)
        };
    }

    // Convert object orientation to fix16 direction
    static int OrientationToFix16(cxx::angle_t orientation)
    {
        return WrapFix16((int) std::lround((SPRITE_ZERO_ANGLE - orientation.to_degrees()) / 360.0f * FIX16_FULL_TURN));
    }

    // Convert fix16 direction to object orientation
    static cxx::angle_t Fix16ToOrientation(int ang16)
    {
        return cxx::angle_t::from_degrees(SPRITE_ZERO_ANGLE - (1.0f * WrapFix16(ang16) / FIX16_FULL_TURN) * 360.0f);
    }

    // Keep fix16 angle within 0..1023
    static int WrapFix16(int ang16) { return ang16 & (FIX16_FULL_TURN - 1); }

    // Whether fix16 angle points to south, east, north or west
    static bool IsFix16OnAxis(int ang16) { return (WrapFix16(ang16) % FIX16_QUARTER_TURN) == 0; }

    // Get nearest of south, east, north and west directions
    static int SnapFix16ToAxis(int ang16)
    {
        return WrapFix16(ang16 + FIX16_EIGHTH_TURN) / FIX16_QUARTER_TURN * FIX16_QUARTER_TURN;
    }

    // Get sine of fix16 angle, fixed point
    static int Fix16Sin(int ang16)
    {
        return (int) (std::sin(WrapFix16(ang16) * FIXED_TWO_PI / FIX16_FULL_TURN) * FIXED_ONE);
    }

    // Convert fix16 angle to direction vector, fixed point
    static glm::ivec2 Fix16ToVector(int ang16)
    {
        return { Fix16Sin(ang16), Fix16Sin(ang16 + FIX16_QUARTER_TURN) };
    }

    // Convert fixed point vector to fix16 angle, uses whole pixels and tangent table
    static int VectorToFix16(const glm::ivec2& vector)
    {
        static const std::array<int, FIX16_QUARTER_TURN> tanTable = []()
        {
            std::array<int, FIX16_QUARTER_TURN> table;
            for (int icurr = 0; icurr < FIX16_QUARTER_TURN; ++icurr)
            {
                table[icurr] = (int) (std::tan(icurr * FIXED_TWO_PI / FIX16_FULL_TURN) * FIXED_ONE);
            }
            return table;
        }();

        const int pixelsX = FixedToPixels(vector.x);
        const int pixelsY = FixedToPixels(vector.y);
        if (pixelsX == 0)
            return (vector.y < 0) ? FIX16_HALF_TURN : 0;

        if (pixelsY == 0)
            return (pixelsX < 0) ? (FIX16_QUARTER_TURN * 3) : FIX16_QUARTER_TURN;

        const int ratio = std::abs(vector.y / pixelsX);
        const unsigned int lastIndex = FIX16_QUARTER_TURN - 1;
        int index = -1;
        unsigned int low = 0;
        unsigned int high = lastIndex;
        unsigned int middle = 0;
        do
        {
            middle = (low + high) / 2;
            if (ratio < tanTable[middle])
            {
                high = middle - 1;
            }
            else if (ratio == tanTable[middle])
            {
                index = middle;
                break;
            }
            else
            {
                low = middle + 1;
            }
        } while (low <= high);

        if (index < 0)
        {
            index = low;
            if ((middle == 1) && (ratio < tanTable[1]))
            {
                index = 0;
            }
            if ((middle == lastIndex) && (tanTable[lastIndex] < ratio))
            {
                index = lastIndex;
            }
        }

        if (pixelsY < 0)
            return (pixelsX < 0) ? ((FIX16_QUARTER_TURN * 3) - index) : (FIX16_QUARTER_TURN + index);

        if (pixelsX >= 0)
            return FIX16_QUARTER_TURN - index;

        return WrapFix16((FIX16_QUARTER_TURN * 3) + index);
    }

    // Convert pixels to map units
    static float PixelsToMapUnits(int pixels) { return (1.0f * pixels) / PIXELS_PER_MAP_UNIT; }

    // Convert map units to pixels
    static int MapUnitsToPixels(float units) { return (int) (units * PIXELS_PER_MAP_UNIT); }

    // Convert pixels to map units
    static glm::vec2 PixelsToMapUnits(const glm::ivec2& pixels)
    {
        return {
            PixelsToMapUnits(pixels.x),
            PixelsToMapUnits(pixels.y)
        };
    }
    static glm::vec3 PixelsToMapUnits(const glm::ivec3& pixels)
    {
        return {
            PixelsToMapUnits(pixels.x),
            PixelsToMapUnits(pixels.y),
            PixelsToMapUnits(pixels.z)
        };
    }

    // Convert map units to pixels
    static glm::ivec2 MapUnitsToPixels(const glm::vec2& units)
    {
        return {
            MapUnitsToPixels(units.x),
            MapUnitsToPixels(units.y)
        };
    }
    static glm::ivec3 MapUnitsToPixels(const glm::vec3& units)
    {
        return {
            MapUnitsToPixels(units.x),
            MapUnitsToPixels(units.y),
            MapUnitsToPixels(units.z)
        };
    }

    // Convert pixels directly to meters
    static float PixelsToMeters(int pixels)
    {
        return ((1.0f * pixels) / PIXELS_PER_MAP_UNIT) * METERS_PER_MAP_UNIT;
    }

    // Convert meters directly to pixels
    static int MetersToPixels(float meters)
    {
        return (int) ((meters / METERS_PER_MAP_UNIT) * PIXELS_PER_MAP_UNIT);
    }

    // Convert pixels directly to meters
    static glm::vec2 PixelsToMeters(const glm::ivec2& pixels)
    {
        return {
            PixelsToMeters(pixels.x),
            PixelsToMeters(pixels.y)
        };
    }
    static glm::vec3 PixelsToMeters(const glm::ivec3& pixels)
    {
        return {
            PixelsToMeters(pixels.x),
            PixelsToMeters(pixels.y),
            PixelsToMeters(pixels.z)
        };
    }

    // Convert fixed point pixels to meters and back
    static float FixedToMeters(int value) { return (float) (value / (double) FIXED_ONE * MAP_SPRITE_SCALE); }
    static int MetersToFixed(float meters) { return (int) std::lround(meters / MAP_SPRITE_SCALE * FIXED_ONE); }

    static glm::vec2 FixedToMeters(const glm::ivec2& position)
    {
        return {
            FixedToMeters(position.x),
            FixedToMeters(position.y)
        };
    }
    static glm::ivec2 MetersToFixed(const glm::vec2& position)
    {
        return {
            MetersToFixed(position.x),
            MetersToFixed(position.y)
        };
    }

    // Convert fixed point to whole pixels or whole map blocks
    static int FixedToPixels(int value) { return value >> 16; }
    static int FixedToBlocks(int value) { return value >> 22; }

    // Convert speed from original game units and back
    static float PixelsPerTickToMetersPerSecond(float speed) { return (speed * MAP_SPRITE_SCALE * GTA_TICKS_PER_SECOND); }
    static float MetersPerSecondToPixelsPerTick(float speed) { return (speed / (MAP_SPRITE_SCALE * GTA_TICKS_PER_SECOND)); }

    // Convert meters directly to pixels
    static glm::ivec2 MetersToPixels(const glm::vec2& meters)
    {
        return {
            MetersToPixels(meters.x),
            MetersToPixels(meters.y)
        };
    }
    static glm::ivec3 MetersToPixels(const glm::vec3& meters)
    {
        return {
            MetersToPixels(meters.x),
            MetersToPixels(meters.y),
            MetersToPixels(meters.z)
        };
    }
};
