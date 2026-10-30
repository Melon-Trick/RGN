/**
@defgroup rgn_ground_query RGN Ground Query

Members in this module are wrappers around the standard math library
*/

#ifndef RGN_GROUND_QUERY_MATH_H
#define RGN_GROUND_QUERY_MATH_H

#include <math.h>

inline float rgnGroundQueryMathFabsf(float x) { return fabsf(x); }
inline float rgnGroundQueryMathSqrtf(float x) { return sqrtf(x); }
inline float rgnGroundQueryMathFloorf(float x) { return floorf(x); }
inline float rgnGroundQueryMathCeilf(float x) { return ceilf(x); }
inline float rgnGroundQueryMathCosf(float x) { return cosf(x); }
inline float rgnGroundQueryMathSinf(float x) { return sinf(x); }
inline float rgnGroundQueryMathAtan2f(float y, float x) { return atan2f(y, x); }
inline bool rgnGroundQueryMathIsfinite(float x)
{
#ifndef RGN_GROUND_QUERY_FAST_MATH
	return isfinite(x);
#else
	// Infinity and NaN are disabled when compiling with -ffast-math
	(void)x;
	return true;
#endif
}

#endif
