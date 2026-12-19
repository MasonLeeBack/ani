/*

File name: bs_geometry.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_geometry.h"

#define AS_VEC(pb)  ((D3DVECTOR*)(pb))
#define AS_FLT(pb)  ((float*)(pb))

static void OffsetBy(BYTE* pb, const D3DVECTOR& origin)
{
    AS_VEC(pb)->x += origin.x;
    AS_VEC(pb)->y += origin.y;
    AS_VEC(pb)->z += origin.z;
}

UINT Stride_FVF(DWORD fvf)
{
    UINT stride = 0;

    if (fvf & D3DFVF_XYZ)     stride = 12;
    if (fvf & D3DFVF_NORMAL)  stride += 12;
    if (fvf & D3DFVF_DIFFUSE) stride += 4;
    if (fvf & D3DFVF_TEX1)    stride += 8;
    if ((fvf & D3DFVF_XYZB1) == D3DFVF_XYZB1) stride += 4;

    return stride;
}

VOID CreateSphere_Strip(FLOAT rad, INT nrings, INT nsegs, const D3DVECTOR& origin,
                        D3DVertexBuffer* pvb, DWORD fvf, FLOAT arc)
{
    UINT stride = Stride_FVF(fvf);
    BYTE* pbytes = (BYTE*)MemAllocContiguous((nsegs + 1) * stride * nrings * 2, 4);

    ASSERT(pvb->Data == 0);
    pvb->Common = 1;
    pvb->Register(pbytes);

    float fRingStep  = arc / (float)nrings;
    float fRingStart = (Pi - arc) * 0.5f - Pi * 0.5f;
    float fSegStep   = (arc + arc) / (float)nsegs;
    float fSegStart  = Pi * 0.5f + (Pi - arc);

    for (int r = 0; r < nrings; r++)
    {
        float ring_angle0 = (float)r * fRingStep - fRingStart;
        float ring_angle1 = (float)(r + 1) * fRingStep - fRingStart;
        float r0 = cosf(ring_angle0) * rad;
        float z0 = sinf(ring_angle0) * rad;
        float r1 = cosf(ring_angle1) * rad;
        float z1 = sinf(ring_angle1) * rad;

        for (int s = 0; s <= nsegs; s++)
        {
            float seg_angle = (float)s * fSegStep + fSegStart;
            float _c = cosf(seg_angle);
            float _s = sinf(seg_angle);

            for (int k = 0; k < 2; k++)     // unrolled in the original
            {
                D3DVECTOR* pv = AS_VEC(pbytes);

                pv->x = _c * (k ? r1 : r0);
                pv->y = _s * (k ? r1 : r0);
                pv->z = k ? z1 : z0;

                if (fvf & D3DFVF_NORMAL)
                {
                    pv[1] = pv[0];
                    Normalize(&pv[1]);
                }
                if (fvf & D3DFVF_TEX1)
                {
                    D3DVECTOR _v = *pv;
                    float* t = AS_FLT(pbytes + stride - 8);

                    Normalize(&_v);
                    t[0] = (_v.x + 1.0f) * 0.5f;
                    t[1] = (_v.z + 1.0f) * -0.5f;
                }

                OffsetBy(pbytes, origin);
                pbytes += stride;
            }
        }
    }
}

VOID CreateCylinderTube_Strip(float fRad, float fLen, int nRings, int nSegs, float fArc,
                              float fUScalar, float fVScalar, const D3DVECTOR& origin,
                              D3DVertexBuffer* pvb, DWORD fvf)
{
    UINT stride = Stride_FVF(fvf);
    BYTE* pb = (BYTE*)MemAllocContiguous((nRings - 1) * (nSegs + 1) * stride * 2, 4);

    ASSERT(pvb->Data == 0);
    pvb->Common = 1;
    pvb->Register(pb);

    float fRingDelta = fLen / ((float)nRings - 1.0f);
    float fSegDelta  = fArc / (float)nSegs;
    float fHalfLen   = fLen * 0.5f;
    float fooHalfLen = 1.0f / fHalfLen;
    float fooArc     = 1.0f / fArc;

    for (int r = 0; r < nRings - 1; r++)
    {
        float fY0 = (float)r * fRingDelta - fHalfLen;
        float fY1 = ((float)r + 1.0f) * fRingDelta - fHalfLen;
        float fU0 = fY0 * fooHalfLen + 1.0f;
        float fU1 = fY1 * fooHalfLen + 1.0f;
        float fweight0 = (fast_sin(fU0 * Pi - Pi * 0.5f) + 1.0f) * 0.5f;
        float fweight1 = (fast_sin(fU1 * Pi - Pi * 0.5f) + 1.0f) * 0.5f;

        for (int s = 0; s <= nSegs; s++)
        {
            float fRadians = (float)s * fSegDelta;
            float _c = cosf(fRadians);
            float _s = sinf(fRadians);
            BYTE* pb1 = pb + stride;
            int offset = 12;

            AS_VEC(pb)->x  = _c * fRad;
            AS_VEC(pb)->y  = fY0;
            AS_VEC(pb)->z  = _s * fRad;
            AS_VEC(pb1)->x = _c * fRad;
            AS_VEC(pb1)->y = fY1;
            AS_VEC(pb1)->z = _s * fRad;

            if ((fvf & D3DFVF_XYZB1) == D3DFVF_XYZB1)
            {
                *AS_FLT(pb + offset)  = fweight0;
                *AS_FLT(pb1 + offset) = fweight1;
                offset += 4;
            }
            if (fvf & D3DFVF_NORMAL)
            {
                AS_VEC(pb + offset)->x = _c;
                AS_VEC(pb + offset)->y = 0.0f;
                AS_VEC(pb + offset)->z = _s;
                *AS_VEC(pb1 + offset) = *AS_VEC(pb + offset);
                offset += 12;
            }
            if (fvf & D3DFVF_DIFFUSE)
            {
                *(DWORD*)(pb + offset)  = (DWORD)(int)((fHalfLen - fabsf(fY0)) * fooHalfLen * 255.0f) << 24;
                *(DWORD*)(pb1 + offset) = (DWORD)(int)((fHalfLen - fabsf(fY1)) * fooHalfLen * 255.0f) << 24;
                offset += 4;
            }
            if (fvf & D3DFVF_TEX1)
            {
                AS_FLT(pb + offset)[0]  = fU0 * fUScalar * 0.5f;
                AS_FLT(pb + offset)[1]  = fRadians * fooArc * fVScalar;
                AS_FLT(pb1 + offset)[0] = fU1 * fUScalar * 0.5f;
                AS_FLT(pb1 + offset)[1] = AS_FLT(pb + offset)[1];
            }

            OffsetBy(pb, origin);
            OffsetBy(pb1, origin);
            pb += stride * 2;
        }
    }
}

VOID CreateQuad_Fan(FLOAT width, FLOAT height, const D3DVECTOR& origin, D3DVertexBuffer* pvb,
                    DWORD fvf, bool bxy_plane)
{
    UINT stride = Stride_FVF(fvf);
    BYTE* pb = (BYTE*)MemAllocContiguous(stride * 4, 4);
    D3DVECTOR* pv[4];
    float w = width * 0.5f;
    float h = height * 0.5f;
    int i;

    ASSERT(pvb->Data == 0);
    pvb->Common = 1;
    pvb->Register(pb);

    for (i = 0; i < 4; i++)
    {
        float dx = (i < 2) ? -w : w;
        float dh = (i == 0 || i == 3) ? h : -h;

        pv[i] = AS_VEC(pb + stride * i);
        pv[i]->x = origin.x + dx;
        pv[i]->y = bxy_plane ? origin.y + dh : origin.y;
        pv[i]->z = bxy_plane ? origin.z : origin.z + dh;
    }

    if (fvf & D3DFVF_NORMAL)
    {
        for (i = 0; i < 4; i++)
        {
            Set(&pv[i][1], 0.0f, 1.0f, 0.0f);
        }
    }

    if (fvf & D3DFVF_TEX1)
    {
        static const float uv[4][2] = { { 0.0f, 1.0f }, { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f } };

        for (i = 0; i < 4; i++)
        {
            AS_FLT(pb + stride * (i + 1) - 8)[0] = uv[i][0];
            AS_FLT(pb + stride * (i + 1) - 8)[1] = uv[i][1];
        }
    }
}

VOID CreateTorus_Strip(float rad_inner, float rad_outer, int nrings, int nsegs,
                       const D3DVECTOR& origin, D3DVertexBuffer* pvb, DWORD fvf)
{
    UINT stride = Stride_FVF(fvf);
    BYTE* pb = (BYTE*)MemAllocContiguous((nrings + 1) * (nsegs + 1) * stride * 2, 4);

    ASSERT(pvb->Data == 0);
    pvb->Common = 1;
    pvb->Register(pb);

    float fSegDelta  = (Pi + Pi) / (float)nsegs;
    float fRingDelta = (Pi + Pi) / (float)nrings;
    float fSegRad    = rad_outer - rad_inner;
    float fSegMid    = (rad_inner + rad_outer) * 0.5f;
    float foo2Pi     = 1.0f / (Pi + Pi);

    for (int s = 0; s < nsegs + 1; s++)
    {
        float s0 = (float)s * fSegDelta;
        float s1 = (float)(s + 1) * fSegDelta;
        float r0 = cosf(s0) * fSegRad + fSegMid;
        float z0 = sinf(s0) * fSegRad;
        float r1 = cosf(s1) * fSegRad + fSegMid;
        float z1 = sinf(s1) * fSegRad;

        for (int r = 0; r < nrings + 1; r++)
        {
            float t = (float)r * fRingDelta;
            float fcos = cosf(t);
            float fsin = sinf(t);
            D3DVECTOR* pv0 = AS_VEC(pb);
            D3DVECTOR* pv1 = AS_VEC(pb + stride);

            pv0->x = r1 * fcos; pv0->y = r1 * fsin; pv0->z = z1;
            pv1->x = r0 * fcos; pv1->y = r0 * fsin; pv1->z = z0;

            if (fvf & D3DFVF_NORMAL)
            {
                Set(&pv0[1], pv0->x - fcos * fSegMid, pv0->y - fsin * fSegMid, pv0->z);
                Normalize(&pv0[1]);
                Set(&pv1[1], pv1->x - fcos * fSegMid, pv1->y - fsin * fSegMid, pv1->z);
                Normalize(&pv1[1]);
            }
            if (fvf & D3DFVF_TEX1)
            {
                // s0/s1 are swapped relative to the positions above; so is the binary.
                AS_FLT(pb + stride - 8)[0]     = s0 * foo2Pi;
                AS_FLT(pb + stride - 8)[1]     = t * foo2Pi;
                AS_FLT(pb + stride * 2 - 8)[0] = s1 * foo2Pi;
                AS_FLT(pb + stride * 2 - 8)[1] = AS_FLT(pb + stride - 8)[1];
            }

            OffsetBy(pb, origin);
            OffsetBy(pb + stride, origin);
            pb += stride * 2;
        }
    }
}
