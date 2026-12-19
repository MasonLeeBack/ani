/*

File name: fastmath.h

SSE replacements for the standard math library, from an early Xbox SDK. Only the
functions this library links are declared.

*/

#ifndef __FASTMATH_H__
#define __FASTMATH_H__

#include <math.h>

float fast_sqrt(float x);
float fast_sin(float x);
float fast_cos(float x);
float fast_pow(float x, float y);

#endif // __FASTMATH_H__
