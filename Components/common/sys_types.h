/**
 * @file    sys_types.h
 * @brief   Global project types, bit manipulation, and math utility macros.
 *
 * Force-included into all C translation units via CMake (-include sys_types.h)
 * so every source file has access to standard types and common utilities without
 * repeating boilerplate #include directives.
 *
 * @author  Nguyen Tiem
 * @date    2026
 * @copyright Copyright (c) 2026 Nguyen Tiem. All rights reserved.
 */

#ifndef SYS_TYPES_H
#define SYS_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @name Fixed-Width Shorthand Types
 *  @{ */
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef int64_t  s64;
typedef float    f32;
typedef double   f64;
/** @} */

/** @brief Generic project-wide status codes. */
typedef enum {
    SYS_OK          =  0, /**< Operation succeeded. */
    SYS_ERR         = -1, /**< Generic error. */
    SYS_BUSY        = -2, /**< Resource is busy. */
    SYS_TIMEOUT     = -3, /**< Operation timed out. */
    SYS_INVALID_ARG = -4  /**< Invalid argument. */
} sys_status_t;

/** @name Bit Manipulation Macros
 *  @{ */
#ifndef BIT
#define BIT(n)                      (1UL << (n))
#endif

#ifndef BIT_SET
#define BIT_SET(val, mask)          ((val) |= (mask))
#endif

#ifndef BIT_CLR
#define BIT_CLR(val, mask)          ((val) &= ~(mask))
#endif

#ifndef BIT_TOGGLE
#define BIT_TOGGLE(val, mask)       ((val) ^= (mask))
#endif

#ifndef BIT_CHECK
#define BIT_CHECK(val, mask)        (((val) & (mask)) != 0U)
#endif

#ifndef BIT_WRITE
#define BIT_WRITE(val, mask, en)    ((en) ? BIT_SET(val, mask) : BIT_CLR(val, mask))
#endif

#ifndef BIT_GET_FIELD
#define BIT_GET_FIELD(val, shift, mask) (((val) >> (shift)) & (mask))
#endif
/** @} */

/** @name Array & Math Utility Macros
 *  @{ */
#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr)             (sizeof(arr) / sizeof((arr)[0]))
#endif

#ifndef MIN
#define MIN(a, b)                   (((a) < (b)) ? (a) : (b))
#endif

#ifndef MAX
#define MAX(a, b)                   (((a) > (b)) ? (a) : (b))
#endif

#ifndef CLAMP
#define CLAMP(val, lo, hi)          (MIN(MAX((val), (lo)), (hi)))
#endif

#ifndef ABS_VAL
#define ABS_VAL(x)                  (((x) < 0) ? -(x) : (x))
#endif

#ifndef DIV_ROUND_UP
#define DIV_ROUND_UP(n, d)          (((n) + (d) - 1U) / (d))
#endif

#ifndef SWAP16
#define SWAP16(x)                   ((uint16_t)(((uint16_t)(x) >> 8U) | ((uint16_t)(x) << 8U)))
#endif

#ifndef SWAP32
#define SWAP32(x)                   ((((uint32_t)(x) & 0x000000FFUL) << 24U) | \
                                     (((uint32_t)(x) & 0x0000FF00UL) <<  8U) | \
                                     (((uint32_t)(x) & 0x00FF0000UL) >>  8U) | \
                                     (((uint32_t)(x) & 0xFF000000UL) >> 24U))
#endif

#ifndef UNUSED_ARG
#define UNUSED_ARG(x)               ((void)(x))
#endif
/** @} */

#ifdef __cplusplus
}
#endif

#endif /* SYS_TYPES_H */
