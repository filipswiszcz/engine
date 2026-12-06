#ifndef ARM_COMMON_H
#define ARM_COMMON_H

#include <cstdint>
#include <algorithm>

#include "math.h"

#define ENGINE_LOG(_m, ...) ((void) 0)
#define ENGINE_ASSERT(_e) ((_e) ? 1 : (ENGINE_LOG("%s,%d: Assertion '%s' failed: \n", __FILE__, __LINE__, #_e), 0))

typedef float f32;
typedef double f64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef Vec2_t v2;
typedef Vec3_t v3;
typedef Vec4_t v4;
// typedef Mat2_t m2;
// typedef Mat3_t m3;
typedef Mat4_t m4;
typedef Quat_t q4;

static_assert(sizeof(f32) == 4, "Float must be exactly 4 bytes");
static_assert(sizeof(f64) == 8, "Double must be exactly 8 bytes");
static_assert(sizeof(v2) == 8, "Vec2 must be exactly 8 bytes");
static_assert(sizeof(v3) == 12, "Vec3 must be exactly 12 bytes");
static_assert(sizeof(v4) == 16, "Vec4 must be exactly 16 bytes");
// static_assert(sizeof(m2) == 16, "Mat2 must be exactly 16 bytes");
// static_assert(sizeof(m3) == 36, "Mat3 must be exactly 36 bytes");
static_assert(sizeof(m4) == 64, "Mat4 must be exactly 64 bytes");

static constexpr u32 KiB = 1024U;
static constexpr u32 MiB = KiB * KiB;

static Vec3_t PREVIEW_CUBE_VERTICES[8] = {
    {-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f}, {0.5f, 0.5f, 0.5f}, {-0.5f, 0.5f, 0.5f}, 
    {-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f}
};

static uint32_t PREVIEW_CUBE_INDICES[36] = {
    0, 2, 1, 0, 3, 2, 4, 3, 0, 4, 7, 3, 4, 1, 5, 4, 0, 1, 
    3, 6, 2, 3, 7, 6, 1, 6, 5, 1, 2, 6, 7, 5, 6, 7, 4, 5
};

static Vec3_t PREVIEW_CONE_VERTICES[10] = {
    {0.0f, 0.5f, 0.0f},
    {-0.5f, -0.5f, 0.0f},
    {-0.3536f, -0.5f, 0.3536f},
    {0.0f, -0.5f, 0.5f},
    {0.3536f, -0.5f, 0.3536f},
    {0.5f, -0.5f, 0.0f},
    {0.3536f, -0.5f, -0.3536f},
    {0.0f, -0.5f, -0.5f},
    {-0.3536f, -0.5f, -0.3536f},
    {0.0f, -0.5f, 0.0f}
};

static uint32_t PREVIEW_CONE_INDICES[48] = {
    0, 2, 1,
    0, 3, 2,
    0, 4, 3,
    0, 5, 4,
    0, 6, 5,
    0, 7, 6,
    0, 8, 7,
    0, 1, 8,

    9, 1, 2,
    9, 2, 3,
    9, 3, 4,
    9, 4, 5,
    9, 5, 6,
    9, 6, 7,
    9, 7, 8,
    9, 8, 1
};

#endif // !ARM_COMMON_H