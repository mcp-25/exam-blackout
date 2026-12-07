/*
 * Standard implementation of expf math function
 *
 * Computacion Paralela, Grado en Informatica (Universidad de Valladolid)
 * 2025/2026
 *
 * (c) 2026, Arturo Gonzalez-Escribano (adapted from a chat with chatGPT)
 *
 * PROTECTED FILE: do not modify.
 */
#ifndef _EXPF_H_
#define _EXPF_H_

#include <stdint.h>
#include <string.h>

#ifndef HD
#  ifdef __CUDACC__
#    define HD __host__ __device__
#  else
#    define HD
#  endif
#endif

HD static inline float fmul_rn_safe(float a, float b)
{
#ifdef __CUDA_ARCH__
    return __fmul_rn(a, b);
#else
    volatile float r = a * b;
    return r;
#endif
}

HD static inline float fadd_rn_safe(float a, float b)
{
#ifdef __CUDA_ARCH__
    return __fadd_rn(a, b);
#else
    volatile float r = a + b;
    return r;
#endif
}

HD static inline float fsub_rn_safe(float a, float b)
{
#ifdef __CUDA_ARCH__
    return __fsub_rn(a, b);
#else
    volatile float r = a - b;
    return r;
#endif
}

HD static inline int float_to_int_rz_safe(float x)
{
#ifdef __CUDA_ARCH__
    return __float2int_rz(x);
#else
    return (int)x;
#endif
}

HD static inline float uint_as_float_safe(uint32_t u)
{
#ifdef __CUDA_ARCH__
    return __uint_as_float(u);
#else
    float f;
    memcpy(&f, &u, sizeof(float));
    return f;
#endif
}

HD static inline float math_expf(float x)
{
    if (x > 88.0f)  return 3.4028234663852886e38f;
    if (x < -87.0f) return 0.0f;

    const float inv_ln2 = 0x1.715476p+0f;
    const float ln2     = 0x1.62e430p-1f;

    float q  = fmul_rn_safe(x, inv_ln2);
    float b  = (x >= 0.0f) ? 0.5f : -0.5f;
    float qb = fadd_rn_safe(q, b);

    int n = float_to_int_rz_safe(qb);

    float nln2 = fmul_rn_safe((float)n, ln2);
    float r    = fsub_rn_safe(x, nln2);

    float r2 = fmul_rn_safe(r, r);
    float r3 = fmul_rn_safe(r2, r);
    float r4 = fmul_rn_safe(r3, r);
    float r5 = fmul_rn_safe(r4, r);

    float er = 1.0f;
    er = fadd_rn_safe(er, r);
    er = fadd_rn_safe(er, fmul_rn_safe(0.5f, r2));
    er = fadd_rn_safe(er, fmul_rn_safe(0.1666666716337204f, r3));
    er = fadd_rn_safe(er, fmul_rn_safe(0.0416666679084301f, r4));
    er = fadd_rn_safe(er, fmul_rn_safe(0.0083333337679505f, r5));

    int e = n + 127;

    if (e <= 0)   return 0.0f;
    if (e >= 255) return 3.4028234663852886e38f;

    float pow2n = uint_as_float_safe((uint32_t)e << 23);

    return fmul_rn_safe(er, pow2n);
}

#endif
