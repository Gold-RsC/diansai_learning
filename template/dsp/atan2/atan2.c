#include "atan2.h"

Float_t Atan2_Fast(Float_t y, Float_t x) {
    Float_t ax  = fabsf(x);
    Float_t ay  = fabsf(y);
    Float_t den = (ax > ay) ? ax : ay;

    if (den == 0.0f) {
        return 0.0f;
    }

    Float_t a = ((ax < ay) ? ax : ay) / den;
    Float_t s = a * a;
    Float_t r = a * (0.9998660f
                     + s * (-0.3302995f
                            + s * (0.1801410f + s * (-0.0851330f + s * 0.0208351f))));

    if (ay > ax) {
        r = 0.5f * MATH_PI - r;
    }
    if (x < 0.0f) {
        r = MATH_PI - r;
    }
    if (y < 0.0f) {
        r = -r;
    }

    return r;
}
