/*

File name: bs_math.h

Vector and matrix helpers. These are inline functions: in the binary every one of
them is emitted by the first module that uses it, which is why the PDB lists them
under unrelated files. The signatures are those of the PDB's decorated names.

Set, Add and Saturate have no symbols here. Set and Add are known from the later
version of this animation; Saturate is only a convenience.

*/

#ifndef __BS_MATH_H__
#define __BS_MATH_H__

#include "fastmath.h"

const float Pi          = 3.14159265358979323846f;
const float DegreeToRad = 0.0174533f;

inline void Set(D3DVECTOR* pres, float x, float y, float z)
{
    pres->x = x;
    pres->y = y;
    pres->z = z;
}

inline void Set(D3DCOLORVALUE* pres, float r, float g, float b, float a)
{
    pres->r = r;
    pres->g = g;
    pres->b = b;
    pres->a = a;
}

inline float Saturate(float f)
{
    if (f < 0.0f) return 0.0f;
    if (f > 1.0f) return 1.0f;
    return f;
}

inline void TransformVector(const D3DVECTOR& v, const D3DMATRIX& mat, D3DVECTOR* pres)
{
    pres->x = v.x * mat._11 + v.y * mat._21 + v.z * mat._31;
    pres->y = v.x * mat._12 + v.y * mat._22 + v.z * mat._32;
    pres->z = v.x * mat._13 + v.y * mat._23 + v.z * mat._33;
}

inline float Length2(const D3DVECTOR& v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

inline float Length(const D3DVECTOR& v)
{
    return fast_sqrt(Length2(v));
}

inline void Normalize(D3DVECTOR* pres)
{
    float oolen = 1.0f / Length(*pres);

    pres->x *= oolen;
    pres->y *= oolen;
    pres->z *= oolen;
}

inline void Cross(const D3DVECTOR& a, const D3DVECTOR& b, D3DVECTOR* pres)
{
    pres->x = a.y * b.z - a.z * b.y;
    pres->y = a.z * b.x - a.x * b.z;
    pres->z = a.x * b.y - a.y * b.x;
}

inline float Dot(const D3DVECTOR& a, const D3DVECTOR& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline void Scale(D3DVECTOR* pres, float s)
{
    pres->x *= s;
    pres->y *= s;
    pres->z *= s;
}

inline void Sub(const D3DVECTOR& lhs, const D3DVECTOR& rhs, D3DVECTOR* pres)
{
    pres->x = lhs.x - rhs.x;
    pres->y = lhs.y - rhs.y;
    pres->z = lhs.z - rhs.z;
}

inline void Add(const D3DVECTOR& a, const D3DVECTOR& b, D3DVECTOR* pres)
{
    pres->x = a.x + b.x;
    pres->y = a.y + b.y;
    pres->z = a.z + b.z;
}

inline bool IsEq(float a, float b)
{
    return fabsf(a - b) <= 1e-5f;
}

inline bool PtsEq(const D3DVECTOR& a, const D3DVECTOR& b)
{
    return IsEq(a.x, b.x) && IsEq(a.y, b.y) && IsEq(a.z, b.z);
}

inline void SetIdentity(D3DMATRIX* pres)
{
    pres->_12 = pres->_13 = pres->_14 = 0.0f;
    pres->_21 = pres->_23 = pres->_24 = 0.0f;
    pres->_31 = pres->_32 = pres->_34 = 0.0f;
    pres->_41 = pres->_42 = pres->_43 = 0.0f;
    pres->_11 = pres->_22 = pres->_33 = pres->_44 = 1.0f;
}

inline void SetXRotation(float r, D3DMATRIX* pres)
{
    float c = cosf(r);
    float s = sinf(r);

    pres->_11 = 1.0f; pres->_12 = 0.0f; pres->_13 = 0.0f; pres->_14 = 0.0f;
    pres->_21 = 0.0f; pres->_22 = c;    pres->_23 = s;    pres->_24 = 0.0f;
    pres->_31 = 0.0f; pres->_32 = -s;   pres->_33 = c;    pres->_34 = 0.0f;
    pres->_41 = 0.0f; pres->_42 = 0.0f; pres->_43 = 0.0f; pres->_44 = 1.0f;
}

inline void SetYRotation(float r, D3DMATRIX* pres)
{
    float c = cosf(r);
    float s = sinf(r);

    pres->_11 = c;    pres->_12 = 0.0f; pres->_13 = s;    pres->_14 = 0.0f;
    pres->_21 = 0.0f; pres->_22 = 1.0f; pres->_23 = 0.0f; pres->_24 = 0.0f;
    pres->_31 = -s;   pres->_32 = 0.0f; pres->_33 = c;    pres->_34 = 0.0f;
    pres->_41 = 0.0f; pres->_42 = 0.0f; pres->_43 = 0.0f; pres->_44 = 1.0f;
}

inline void SetZRotation(float r, D3DMATRIX* pres)
{
    float c = cosf(r);
    float s = sinf(r);

    pres->_11 = c;    pres->_12 = s;    pres->_13 = 0.0f; pres->_14 = 0.0f;
    pres->_21 = -s;   pres->_22 = c;    pres->_23 = 0.0f; pres->_24 = 0.0f;
    pres->_31 = 0.0f; pres->_32 = 0.0f; pres->_33 = 1.0f; pres->_34 = 0.0f;
    pres->_41 = 0.0f; pres->_42 = 0.0f; pres->_43 = 0.0f; pres->_44 = 1.0f;
}

// 3x3 product; the translation is cleared.
inline void MulMats(const D3DMATRIX& a, const D3DMATRIX& b, D3DMATRIX* pres)
{
    pres->_11 = a._11 * b._11 + a._12 * b._21 + a._13 * b._31;
    pres->_12 = a._11 * b._12 + a._12 * b._22 + a._13 * b._32;
    pres->_13 = a._11 * b._13 + a._12 * b._23 + a._13 * b._33;
    pres->_14 = 0.0f;
    pres->_21 = a._21 * b._11 + a._22 * b._21 + a._23 * b._31;
    pres->_22 = a._21 * b._12 + a._22 * b._22 + a._23 * b._32;
    pres->_23 = a._21 * b._13 + a._22 * b._23 + a._23 * b._33;
    pres->_24 = 0.0f;
    pres->_31 = a._31 * b._11 + a._32 * b._21 + a._33 * b._31;
    pres->_32 = a._31 * b._12 + a._32 * b._22 + a._33 * b._32;
    pres->_33 = a._31 * b._13 + a._32 * b._23 + a._33 * b._33;
    pres->_34 = 0.0f;
    pres->_41 = pres->_42 = pres->_43 = 0.0f;
    pres->_44 = 1.0f;
}

inline void ConcatMats(const D3DMATRIX& a, const D3DMATRIX& b, D3DMATRIX* pres)
{
    MulMats(a, b, pres);
    TransformVector(*(const D3DVECTOR*)&a._41, b, (D3DVECTOR*)&pres->_41);
    pres->_41 += b._41;
    pres->_42 += b._42;
    pres->_43 += b._43;
    pres->_14 = pres->_24 = pres->_34 = 0.0f;
    pres->_44 = 1.0f;
}

inline void SetXYZRotation(float x, float y, float z, D3DMATRIX* pres)
{
    D3DMATRIX matx, maty, matz, matxy;

    SetXRotation(x, &matx);
    SetYRotation(y, &maty);
    MulMats(matx, maty, &matxy);
    SetZRotation(z, &matz);
    MulMats(matz, matxy, pres);
}

inline void SetLookAt(const D3DVECTOR& cam, const D3DVECTOR& look, const D3DVECTOR& up, D3DMATRIX* pres)
{
    D3DVECTOR zAxis = look;
    D3DVECTOR xAxis, yAxis, inv_cam, r_inv_cam;

    zAxis.x -= cam.x;
    zAxis.y -= cam.y;
    zAxis.z -= cam.z;
    Normalize(&zAxis);

    Cross(zAxis, up, &xAxis);
    Normalize(&xAxis);

    Cross(xAxis, zAxis, &yAxis);

    pres->_11 = xAxis.x; pres->_12 = yAxis.x; pres->_13 = zAxis.x; pres->_14 = 0.0f;
    pres->_21 = xAxis.y; pres->_22 = yAxis.y; pres->_23 = zAxis.y; pres->_24 = 0.0f;
    pres->_31 = xAxis.z; pres->_32 = yAxis.z; pres->_33 = zAxis.z; pres->_34 = 0.0f;
    pres->_41 = pres->_42 = pres->_43 = 0.0f;                      pres->_44 = 1.0f;

    inv_cam.x = -cam.x;
    inv_cam.y = -cam.y;
    inv_cam.z = -cam.z;
    TransformVector(inv_cam, *pres, &r_inv_cam);

    pres->_41 = r_inv_cam.x;
    pres->_42 = r_inv_cam.y;
    pres->_43 = r_inv_cam.z;
}

// Inverse of a rotation + translation matrix.
inline void SetInverse(const D3DMATRIX& mat, D3DMATRIX* pres)
{
    D3DVECTOR inv_trans, r_inv_trans;

    pres->_11 = mat._11; pres->_12 = mat._21; pres->_13 = mat._31; pres->_14 = 0.0f;
    pres->_21 = mat._12; pres->_22 = mat._22; pres->_23 = mat._32; pres->_24 = 0.0f;
    pres->_31 = mat._13; pres->_32 = mat._23; pres->_33 = mat._33; pres->_34 = 0.0f;

    inv_trans.x = -mat._41;
    inv_trans.y = -mat._42;
    inv_trans.z = -mat._43;
    TransformVector(inv_trans, *pres, &r_inv_trans);

    pres->_41 = r_inv_trans.x;
    pres->_42 = r_inv_trans.y;
    pres->_43 = r_inv_trans.z;
    pres->_44 = 1.0f;
}

inline void SetProjection(float fov, float aspect, float near_plane, float far_plane, D3DMATRIX* pres)
{
    float fov2 = fov * 0.5f;
    float c = cosf(fov2);
    float s = sinf(fov2);
    float w = c / s;
    float q = far_plane / (far_plane - near_plane);

    pres->_11 = w * aspect; pres->_12 = 0.0f; pres->_13 = 0.0f;            pres->_14 = 0.0f;
    pres->_21 = 0.0f;       pres->_22 = w;    pres->_23 = 0.0f;            pres->_24 = 0.0f;
    pres->_31 = 0.0f;       pres->_32 = 0.0f; pres->_33 = q;               pres->_34 = 1.0f;
    pres->_41 = 0.0f;       pres->_42 = 0.0f; pres->_43 = -(q * near_plane); pres->_44 = 0.0f;
}

#endif // __BS_MATH_H__
