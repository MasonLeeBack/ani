/*

File name: fastmath.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).
The assembly bodies are the original instructions; the data is named by the PDB.

*/

#include "precomp.h"

// The constants keep the names they have in the PDB; those of fast_pow share names
// with those of fast_sin there, so they carry a prefix here.
#define M128_CONST(Name, Val) \
    __declspec(align(16)) static const float _m128const_##Name[4] = { Val, Val, Val, Val }
#define M128_CONST_TYPE(Name, Val, Type) \
    __declspec(align(16)) static const Type _m128const_##Name[4] = { Val, Val, Val, Val }

M128_CONST(am_1, 1.0f);
M128_CONST(am_0p5, 0.5f);
M128_CONST(am_3_over_2, 3.0f / 2.0f);
M128_CONST(am_2_over_pi, 0.63661977236758134308f);
M128_CONST_TYPE(am_inv_sign_mask, 0x7fffffff, DWORD);
M128_CONST_TYPE(am_min_pos_norm, 0x00800000, DWORD);
M128_CONST_TYPE(am_inv_mant_mask, 0x807fffff, DWORD);

// sin(x * Pi / 2)
static const float p0 =  0.15707963267948963959e1f;
static const float p1 = -0.64596409750621907082e0f;
static const float p2 =  0.7969262624561800806e-1f;
static const float p3 = -0.468175413106023168e-2f;

// log2(x)
static const float pow_p0 = -7.89580278884799154124e-1f;
static const float pow_p1 =  1.63866645699558079767e1f;
static const float pow_p2 = -6.41409952958715622951e1f;
static const float pow_q0 = -3.56722798256324312549e1f;
static const float pow_q1 =  3.12093766372244180303e2f;
static const float pow_q2 = -7.69691943550460008604e2f;
static const float pow_rsqrt2 = 7.07106781186547524401e-1f;
static const float pow_c0 = 1.44269504088896340735992f;

// 2^x
static const float pow_r0 = 2.30933477057345225087e-2f;
static const float pow_r1 = 2.02020656693165307700e1f;
static const float pow_r2 = 1.51390680115615096133e3f;
static const float pow_s0 = 2.33184211722314911771e2f;
static const float pow_s1 = 4.36821166879210612817e3f;
static const float pow_fmax = 128.0f;
static const float pow_fmin = -127.0f;

#ifdef ANI_WIN32

//
// Intrinsic versions of the assembly below (x64 has no inline assembly). They use the
// same instructions in the same order, so the results are the same too.
//

#include <xmmintrin.h>
#include <emmintrin.h>

#define SS(f)       _mm_set_ss(f)
#define BITS(dw)    _mm_castsi128_ps(_mm_cvtsi32_si128((int)(dw)))
#define MUL(a, b)   _mm_mul_ss(a, b)
#define ADD(a, b)   _mm_add_ss(a, b)
#define SUB(a, b)   _mm_sub_ss(a, b)

// x * (1 / sqrt(x)), one Newton-Raphson step
float fast_sqrt(float x)
{
    __m128 v = SS(x);
    __m128 r = _mm_rsqrt_ss(v);
    __m128 t = MUL(MUL(MUL(MUL(v, r), r), r), SS(0.5f));

    return _mm_cvtss_f32(MUL(SUB(MUL(r, SS(1.5f)), t), v));
}

// f is in [0, 1) quadrants, "sign" is the sign of the result
static float SinQuadrant(__m128 f, int quadrant, DWORD sign)
{
    __m128 f2, r;

    f = SUB(f, _mm_cvtsi32_ss(_mm_setzero_ps(), quadrant));
    if (quadrant & 1)
        f = SUB(SS(1.0f), f);

    f2 = MUL(f, f);
    r = MUL(f2, SS(p3));
    r = MUL(ADD(r, SS(p2)), f2);
    r = MUL(ADD(r, SS(p1)), f2);
    r = ADD(r, SS(p0));

    return _mm_cvtss_f32(MUL(r, _mm_or_ps(f, BITS(sign))));
}

// quarter-wave reduction, 7th order odd polynomial
float fast_sin(float x)
{
    __m128 v = SS(x);
    __m128 f = MUL(_mm_and_ps(v, BITS(0x7fffffff)), SS(_m128const_am_2_over_pi[0]));
    int q = _mm_cvttss_si32(f);
    DWORD sign = (DWORD)_mm_cvtsi128_si32(_mm_castps_si128(v)) & 0x80000000;

    return SinQuadrant(f, q, sign ^ (((DWORD)q << 30) & 0x80000000));
}

// fast_sin shifted by one quadrant
float fast_cos(float x)
{
    __m128 f = ADD(MUL(_mm_and_ps(SS(x), BITS(0x7fffffff)), SS(_m128const_am_2_over_pi[0])), SS(1.0f));
    int q = _mm_cvttss_si32(f);

    return SinQuadrant(f, q, ((DWORD)q << 30) & 0x80000000);
}

// 2^(y * log2(x)); returns 0 for x <= 0
float fast_pow(float x, float y)
{
    __m128 m, half, s, s2, p, q, l, i, f, f2;
    int e, n;
    DWORD bits;

    if (!(x > 0.0f))
        return 0.0f;

    // x = m * 2^e
    m = _mm_max_ss(SS(x), BITS(0x00800000));
    bits = (DWORD)_mm_cvtsi128_si32(_mm_castps_si128(m));
    m = _mm_or_ps(_mm_and_ps(m, BITS(0x807fffff)), SS(1.0f));
    e = (int)(bits >> 23) - 127;
    half = SS(1.0f);
    if (_mm_comilt_ss(m, SS(pow_rsqrt2)))
    {
        half = SS(0.5f);
        e -= 1;
    }

    // y * log2(x)
    s = MUL(SUB(m, half), _mm_rcp_ss(ADD(m, half)));
    s = ADD(s, s);
    s2 = MUL(s, s);
    p = MUL(ADD(MUL(SS(pow_p0), s2), SS(pow_p1)), s2);
    p = MUL(ADD(p, SS(pow_p2)), s2);
    q = MUL(ADD(MUL(SS(pow_q0), s2), SS(pow_q1)), s2);
    q = MUL(_mm_rcp_ss(ADD(q, SS(pow_q2))), s);
    l = MUL(ADD(s, MUL(p, q)), MUL(SS(y), SS(pow_c0)));
    l = ADD(l, MUL(_mm_cvtsi32_ss(_mm_setzero_ps(), e), SS(y)));
    l = _mm_min_ss(_mm_max_ss(l, SS(pow_fmin)), SS(pow_fmax));

    // 2^l
    i = ADD(SS(0.5f), l);
    n = _mm_cvttss_si32(i) - (_mm_comilt_ss(i, _mm_setzero_ps()) ? 1 : 0);
    f = SUB(l, _mm_cvtsi32_ss(_mm_setzero_ps(), n));
    f2 = MUL(f, f);
    q = ADD(MUL(SS(pow_s0), f2), SS(pow_s1));
    p = MUL(ADD(MUL(SS(pow_r0), f2), SS(pow_r1)), f2);
    p = MUL(ADD(p, SS(pow_r2)), f);
    p = MUL(p, _mm_rcp_ss(SUB(q, p)));
    p = ADD(ADD(p, p), SS(1.0f));

    return _mm_cvtss_f32(MUL(BITS(((DWORD)(n + 127) & 0xff) << 23), p));
}

#else // ANI_WIN32

// x * (1 / sqrt(x)), one Newton-Raphson step
float fast_sqrt(float x)
{
    float f;

    __asm
    {
        movss xmm0, DWORD PTR x
        rsqrtss xmm1, xmm0
        movss xmm2, xmm0
        mulss xmm0, xmm1
        mulss xmm0, xmm1
        mulss xmm0, xmm1
        mulss xmm0, DWORD PTR _m128const_am_0p5
        mulss xmm1, DWORD PTR _m128const_am_3_over_2
        subss xmm1, xmm0
        mulss xmm1, xmm2
        movss DWORD PTR f, xmm1
    }

    return f;
}

// quarter-wave reduction, 7th order odd polynomial
float fast_sin(float x)
{
    __asm
    {
        movss xmm0, DWORD PTR x
        andps xmm0, XMMWORD PTR _m128const_am_inv_sign_mask
        mov eax, DWORD PTR x
        mulss xmm0, DWORD PTR _m128const_am_2_over_pi
        and eax, 0x80000000
        cvttss2si ecx, xmm0
        mov edx, ecx
        shl edx, 0x1e
        cvtsi2ss xmm1, ecx
        and edx, 0x80000000
        and ecx, 0x1
        subss xmm0, xmm1
        je L1
        movss xmm1, DWORD PTR _m128const_am_1
        subss xmm1, xmm0
        movss xmm0, xmm1
L1:
        movss xmm1, xmm0
        mulss xmm0, xmm0
        xor eax, edx
        movss xmm2, xmm0
        mulss xmm0, DWORD PTR p3
        mov DWORD PTR x, eax
        addss xmm0, DWORD PTR p2
        mulss xmm0, xmm2
        movss xmm3, DWORD PTR x
        addss xmm0, DWORD PTR p1
        mulss xmm0, xmm2
        orps xmm1, xmm3
        addss xmm0, DWORD PTR p0
        mulss xmm0, xmm1
        movss DWORD PTR x, xmm0
    }

    return x;
}

// fast_sin shifted by one quadrant
float fast_cos(float x)
{
    __asm
    {
        movss xmm0, DWORD PTR x
        andps xmm0, XMMWORD PTR _m128const_am_inv_sign_mask
        mulss xmm0, DWORD PTR _m128const_am_2_over_pi
        addss xmm0, DWORD PTR _m128const_am_1
        cvttss2si ecx, xmm0
        mov edx, ecx
        shl edx, 0x1e
        cvtsi2ss xmm1, ecx
        and edx, 0x80000000
        and ecx, 0x1
        subss xmm0, xmm1
        je L1
        movss xmm1, DWORD PTR _m128const_am_1
        subss xmm1, xmm0
        movss xmm0, xmm1
L1:
        movss xmm1, xmm0
        mulss xmm0, xmm0
        mov DWORD PTR x, edx
        movss xmm2, xmm0
        mulss xmm0, DWORD PTR p3
        addss xmm0, DWORD PTR p2
        mulss xmm0, xmm2
        movss xmm3, DWORD PTR x
        addss xmm0, DWORD PTR p1
        mulss xmm0, xmm2
        orps xmm1, xmm3
        addss xmm0, DWORD PTR p0
        mulss xmm0, xmm1
        movss DWORD PTR x, xmm0
    }

    return x;
}

// 2^(y * log2(x)); returns 0 for x <= 0
float fast_pow(float x, float y)
{
    __asm
    {
        movss xmm0, DWORD PTR x
        movss xmm1, DWORD PTR y
        xorps xmm7, xmm7
        comiss xmm7, xmm0
        movss xmm7, DWORD PTR _m128const_am_inv_mant_mask
        maxss xmm0, DWORD PTR _m128const_am_min_pos_norm
        jae L3
        movss xmm3, DWORD PTR _m128const_am_1
        movss DWORD PTR x, xmm0
        andps xmm0, xmm7
        orps xmm0, xmm3
        comiss xmm0, DWORD PTR pow_rsqrt2
        movss xmm7, xmm0
        jb L1
        xor ecx, ecx
        movss xmm2, xmm3
        jmp L2
L1:
        mov ecx, 0x1
        movss xmm2, DWORD PTR _m128const_am_0p5
L2:
        addss xmm7, xmm2
        subss xmm0, xmm2
        mov edx, DWORD PTR x
        rcpss xmm7, xmm7
        mulss xmm0, xmm7
        addss xmm0, xmm0
        shr edx, 0x17
        movss xmm4, DWORD PTR pow_p0
        movss xmm6, DWORD PTR pow_q0
        sub edx, 0x7f
        movss xmm2, xmm0
        mulss xmm2, xmm2
        mulss xmm4, xmm2
        sub edx, ecx
        movss xmm5, DWORD PTR pow_p1
        mulss xmm6, xmm2
        cvtsi2ss xmm3, edx
        movss xmm7, DWORD PTR pow_q1
        addss xmm4, xmm5
        mulss xmm3, xmm1
        addss xmm6, xmm7
        movss xmm5, DWORD PTR pow_p2
        mulss xmm4, xmm2
        movss xmm7, DWORD PTR pow_q2
        mulss xmm6, xmm2
        addss xmm4, xmm5
        mulss xmm1, DWORD PTR pow_c0
        addss xmm6, xmm7
        mulss xmm4, xmm2
        rcpss xmm6, xmm6
        mulss xmm6, xmm0
        movss xmm5, DWORD PTR _m128const_am_0p5
        mulss xmm4, xmm6
        addss xmm0, xmm4
        xorps xmm7, xmm7
        mulss xmm0, xmm1
        addss xmm0, xmm3
        maxss xmm0, DWORD PTR pow_fmin
        minss xmm0, DWORD PTR pow_fmax
        xor ecx, ecx
        addss xmm5, xmm0
        mov edx, 0x1
        comiss xmm5, xmm7
        cvttss2si eax, xmm5
        cmovb ecx, edx
        sub eax, ecx
        cvtsi2ss xmm5, eax
        add eax, 0x7f
        subss xmm0, xmm5
        movss xmm2, xmm0
        mulss xmm2, xmm2
        movss xmm6, DWORD PTR pow_s0
        movss xmm4, DWORD PTR pow_r0
        mulss xmm6, xmm2
        movss xmm7, DWORD PTR pow_s1
        and eax, 0xff
        mulss xmm4, xmm2
        movss xmm5, DWORD PTR pow_r1
        shl eax, 0x17
        addss xmm6, xmm7
        addss xmm4, xmm5
        movss xmm5, DWORD PTR pow_r2
        mulss xmm4, xmm2
        addss xmm4, xmm5
        mulss xmm4, xmm0
        mov DWORD PTR x, eax
        subss xmm6, xmm4
        movss xmm7, DWORD PTR _m128const_am_1
        rcpss xmm6, xmm6
        mulss xmm4, xmm6
        movss xmm0, DWORD PTR x
        addss xmm4, xmm4
        addss xmm4, xmm7
        mulss xmm0, xmm4
        jmp L4
L3:
        xorps xmm0, xmm0
L4:
        movss DWORD PTR x, xmm0
    }

    return x;
}

// Compiler helper: float to int with truncation.
extern "C" long __cdecl _ftol(float x)
{
    DWORD result[2];
    WORD newcw, oldcw;

    __asm
    {
        fnstcw oldcw
        mov ax, oldcw
        or ah, 0ch
        mov newcw, ax
        fldcw newcw
        fistp QWORD PTR result
        fldcw oldcw
    }

    return result[0];
}

#endif // ANI_WIN32
