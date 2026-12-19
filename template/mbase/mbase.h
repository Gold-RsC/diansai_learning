#ifndef MBASE_H
#define MBASE_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#define unused(x) (void)(x)

typedef float Float_t;

#ifndef MATH_PI
#define MATH_PI 3.1415926f
#endif

#ifndef MATH_2PI
#define MATH_2PI (2.0f * MATH_PI)
#endif

#ifndef MATH_SQRT2
#define MATH_SQRT2 1.41421356f
#endif

#ifndef GRID_FREQUENCY
#define GRID_FREQUENCY 50.0f
#endif

#ifndef numof
#define numof(x) (sizeof(x) / sizeof(x[0]))
#endif

#ifndef min
#define min(x, y) ((x) < (y) ? (x) : (y))
#endif

#ifndef max
#define max(x, y) ((x) > (y) ? (x) : (y))
#endif

#ifndef clamp
#define clamp(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#endif

#ifndef diff
#define diff(x, y) fabsf((x) - (y))
#endif

typedef struct {
    Float_t voltage;
    Float_t current;
    Float_t power;
} Power_t;

#endif
