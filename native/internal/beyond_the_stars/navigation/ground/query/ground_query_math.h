/**
@defgroup bts_ground_query BTS Ground Query

Members in this module are wrappers around the standard math library
*/

#ifndef BTS_GROUND_QUERY_MATH_H
#define BTS_GROUND_QUERY_MATH_H

#include <math.h>

inline float btsGroundQueryMathFabsf(float x) { return fabsf(x); }
inline float btsGroundQueryMathSqrtf(float x) { return sqrtf(x); }
inline float btsGroundQueryMathFloorf(float x) { return floorf(x); }
inline float btsGroundQueryMathCeilf(float x) { return ceilf(x); }
inline float btsGroundQueryMathCosf(float x) { return cosf(x); }
inline float btsGroundQueryMathSinf(float x) { return sinf(x); }
inline float btsGroundQueryMathAtan2f(float y, float x) { return atan2f(y, x); }
inline bool btsGroundQueryMathIsfinite(float x)
{
#ifndef BTS_GROUND_QUERY_FAST_MATH
	return isfinite(x);
#else
	// Infinity and NaN are disabled when compiling with -ffast-math
	(void)x;
	return true;
#endif
}

#endif
