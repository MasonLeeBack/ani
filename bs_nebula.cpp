/*

File name: bs_nebula.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

The render functions (render, renderMotes, setupRenderer, resetRenderer) are
not present in this binary.

*/

#include "precomp.h"
#include "bs_app.h"
#include "bs_geometry.h"
#include "bs_texgen.h"
#include "bs_prand.h"

extern BsApp gBsApp;

void BsNebula::create()
{
    BsQRand rng;
    D3DVECTOR origin;
    int g;

    Set(&origin, 0.0f, 0.0f, 0.0f);

    CylinderMesh.dwFVF    = D3DFVF_XYZB1 | D3DFVF_DIFFUSE | D3DFVF_TEX1;
    CylinderMesh.nStride  = Stride_FVF(CylinderMesh.dwFVF);
    CylinderMesh.nVts     = 682;
    CylinderMesh.primType = D3DPT_TRIANGLESTRIP;
    CreateCylinderTube_Strip(3.0f, 45.0f, 12, 30, Pi + Pi, 1.0f, 2.0f, origin, &CylinderMesh.VB, CylinderMesh.dwFVF);

    PlaneMesh.dwFVF    = D3DFVF_XYZ | D3DFVF_TEX1;
    PlaneMesh.nStride  = Stride_FVF(PlaneMesh.dwFVF);
    PlaneMesh.nVts     = 4;
    PlaneMesh.primType = D3DPT_TRIANGLEFAN;
    CreateQuad_Fan(10.0f, 10.0f, origin, &PlaneMesh.VB, PlaneMesh.dwFVF, false);

    MoteMesh.dwFVF    = D3DFVF_XYZ | D3DFVF_TEX1;
    MoteMesh.nStride  = Stride_FVF(MoteMesh.dwFVF);
    MoteMesh.nVts     = 4;
    MoteMesh.primType = D3DPT_TRIANGLEFAN;
    CreateQuad_Fan(1.0f, 1.0f, origin, &MoteMesh.VB, MoteMesh.dwFVF, true);

    CreateAlphaCircleTexture(1200, 0xbabeface, &AlphaMask);

    rng.SetSeed(0xd00ff00d);
    for (g = 0; g < 5; g++)
    {
        CreatePlasmaTexture(256, g ? 1500 : 500, rng.Rand(-1), ((g & 1) << 7) | 0x7fff7f, 0x406426, true,
                            255, 60, &GreenPlasmaTex[g]);
    }

    rng.SetSeed(23);
    for (g = 0; g < 5; g++)
        CreatePlasmaTexture(128, 1200, rng.Rand(-1), 0x7fffff, 0x77b4c4, true, 255, 50, &BluePlasmaTex[g]);

    init();
}

void BsNebula::init()
{
    BsQRand rng;
    D3DMATRIX mat, otw0, otw1, tmp;
    int m;

    fTime = 0.0f;
    nActiveMotes = gBsApp.bootIteration / 10 % 18 + 12;

    rng.SetSeed(gBsApp.bootIteration / 10 * 100 + 0xbabeface);
    for (m = 0; m < nActiveMotes; m++)
    {
        D3DTexture* ptex = &BluePlasmaTex[rng.Rand(5)];
        D3DVECTOR pos;
        float falpha, fstart;

        pos.x = (float)(rng.Rand(100) - 50);
        pos.y = (float)(rng.Rand(100) - 20);
        pos.z = (float)(rng.Rand(100) - 50);
        Normalize(&pos);
        pos.y *= (float)rng.Rand(50) + 50.0f;
        pos.z *= (float)rng.Rand(50) + 1.0f;
        pos.x *= (float)rng.Rand(50) + 1.0f;

        falpha = (float)(rng.Rand(50) + 50) * 0.001f + 0.1f;
        fstart = (float)rng.Rand(100) * 0.02f + (float)m * 0.1f;

        SetIdentity(&otw0);
        otw0._11 = 2.0f;
        otw0._33 = 2.0f;
        otw0._41 = pos.x;
        otw0._42 = pos.y;
        otw0._43 = pos.z;

        motes[m].init(fstart, fstart + 6.5f, fstart + 0.4f, fstart + 5.0f, 1.0f, &MoteMesh, ptex, otw0,
                      0.275f, 0.275f, 1.4f, 1.4f, falpha, 0x3fffff);
    }

    SetIdentity(&mat);
    rng.SetSeed(gBsApp.bootIteration / 10 * 100 + 0xbabeface);
    for (m = 0; m < 4; m++)
    {
        float f = (float)(m + 1);

        SetYRotation((float)rng.Rand(360) * DegreeToRad, &otw0);
        mat._11 = 1.85f * f;
        mat._22 = 1.55f;
        mat._33 = f * 1.55f;
        tmp = otw0;
        ConcatMats(mat, tmp, &otw0);
        otw0._42 = 25.0f;

        otw1 = otw0;
        if (m & 1)
        {
            otw1._41 = f * 1.5f;
            otw1._43 = f + f;
        }
        else
        {
            otw1._41 = f * -1.25f;
            otw1._43 = f * -1.5f;
        }

        cylinders[m].init(3.25f, 9.5f, 4.75f, 6.0f, min(1.0f, (f + f) * 0.25f), &CylinderMesh,
                          &GreenPlasmaTex[m % 5], otw0, otw1);
    }

    rng.SetSeed(gBsApp.bootIteration / 10 * 100 + 0xbabeface);
    SetIdentity(&otw0);
    for (m = 0; m < 5; m++)
    {
        otw0._41 = ((float)rng.Rand(100) - 50.0f) * 0.5f;
        otw0._42 = (float)rng.Rand(100) * 0.5f + 60.0f;
        otw0._43 = ((float)rng.Rand(100) - 50.0f) * 0.5f;
        otw0._11 = 7.0f;
        otw0._33 = 7.0f;

        greenPlanes[m].init(2.75f, (float)rng.Rand(75) * 0.01f + 9.5f, 6.0f, 7.0f, 0.35f, &PlaneMesh,
                            &GreenPlasmaTex[m % 5], otw0);
    }

    rng.SetSeed(gBsApp.bootIteration / 10 * 100 + 0x34598);
    SetIdentity(&otw0);
    for (m = 0; m < 5; m++)
    {
        float ffade_out_start, fend;

        otw0._41 = ((float)rng.Rand(100) - 50.0f) * 0.2f;
        otw0._42 = (float)rng.Rand(100) + 90.0f;
        otw0._43 = ((float)rng.Rand(100) - 50.0f) * 0.2f;
        otw0._11 = otw0._33 = (m == 0) ? 5.0f : 2.0f;

        ffade_out_start = 6.25f - (float)rng.Rand(50) * 0.02f;
        fend            = (float)rng.Rand(75) * 0.01f + 8.0f;
        bluePlanes[m].init(3.0f, fend, 5.5f, ffade_out_start, 0.45f, &PlaneMesh, &BluePlasmaTex[m % 5], otw0);
    }

    SetIdentity(&otw0);
    otw0._11 = 1.5f;
    otw0._33 = 1.5f;
    otw0._41 = 0.0f;
    otw0._42 = 15.0f;
    otw0._43 = 0.0f;
    tubePlane.init(2.5f, 4.25f, 3.0f, 3.0f, 1.0f, &PlaneMesh, &GreenPlasmaTex[0], otw0);
}

void BsNebula::advanceTime(float ftime_elapsed)
{
    int i;

    for (i = 0; i < nActiveMotes; i++) motes[i].advanceTime(ftime_elapsed);
    for (i = 0; i < 4; i++)            cylinders[i].advanceTime(ftime_elapsed);
    for (i = 0; i < 5; i++)            bluePlanes[i].advanceTime(ftime_elapsed);
    for (i = 0; i < 5; i++)            greenPlanes[i].advanceTime(ftime_elapsed);
    tubePlane.advanceTime(ftime_elapsed);

    fTime = ftime_elapsed;
}

void BsNebula::VertexBlendFO::init(float fstart, float fend, float ffade_in_end, float ffade_out_start,
                                   float fmax_alpha, BsMesh* pmesh, LPDIRECT3DTEXTURE8 ptex,
                                   const D3DMATRIX& otw, const D3DMATRIX& blend)
{
    FadeObject::init(fstart, fend, ffade_in_end, ffade_out_start, fmax_alpha, pmesh, ptex, otw);
    matBlend = blend;
}

void BsNebula::MoteFO::init(float fstart, float fend, float ffade_in_end, float ffade_out_start,
                            float fmax_alpha, BsMesh* pmesh, LPDIRECT3DTEXTURE8 ptex, const D3DMATRIX& otw,
                            float fscalex, float fscaley, float fglow_scalex, float fglow_scaley,
                            float fmax_glow_alpha, DWORD dwclr)
{
    FadeObject::init(fstart, fend, ffade_in_end, ffade_out_start, fmax_alpha, pmesh, ptex, otw);
    fScaleX       = fscalex;
    fScaleY       = fscaley;
    fGlowScaleX   = fglow_scalex;
    fGlowScaleY   = fglow_scaley;
    fMaxGlowAlpha = fmax_glow_alpha;
    fGlowAlpha    = fMaxGlowAlpha;
    dwClr         = dwclr;
}

void BsNebula::MoteFO::advanceTime(float ftime)
{
    FadeObject::advanceTime(ftime);

    if (!bVisible)
    {
        fGlowAlpha = 0.0f;
        return;
    }

    if (ftime <= fFadeInEnd)
    {
        if (fStart == fFadeInEnd)
            fGlowAlpha = fMaxGlowAlpha;
        else
            fGlowAlpha = (1.0f - (fFadeInEnd - ftime) / (fFadeInEnd - fStart)) * fMaxGlowAlpha;
    }
    else if (ftime >= fFadeOutStart)
    {
        if (fEnd == fFadeOutStart)
            fGlowAlpha = 0.0f;
        else
            fGlowAlpha = (fEnd - ftime) * fMaxGlowAlpha / (fEnd - fFadeOutStart);
    }
    else
    {
        fGlowAlpha = fMaxGlowAlpha;
    }

    fGlowAlpha = max(0.0f, min(fGlowAlpha, fMaxGlowAlpha));
}

void BsNebula::FadeObject::init(float fstart, float fend, float ffade_in_end, float ffade_out_start,
                                float fmax_alpha, BsMesh* pmesh, LPDIRECT3DTEXTURE8 ptex, const D3DMATRIX& otw)
{
    fStart        = fstart;
    fEnd          = fend;
    fFadeInEnd    = ffade_in_end;
    fFadeOutStart = ffade_out_start;
    fMaxAlpha     = fmax_alpha;
    pMesh         = pmesh;
    pTex          = ptex;
    matOTW        = otw;
}

void BsNebula::FadeObject::advanceTime(float ftime)
{
    bVisible = (ftime >= fStart && ftime <= fEnd);

    if (!bVisible)
    {
        fAlpha = 0.0f;
        return;
    }

    if (ftime <= fFadeInEnd)
    {
        if (fStart == fFadeInEnd)
            fAlpha = fMaxAlpha;
        else
            fAlpha = (1.0f - (fFadeInEnd - ftime) / (fFadeInEnd - fStart)) * fMaxAlpha;
    }
    else if (ftime >= fFadeOutStart)
    {
        if (fEnd == fFadeOutStart)
            fAlpha = 0.0f;
        else
            fAlpha = (fEnd - ftime) * fMaxAlpha / (fEnd - fFadeOutStart);
    }
    else
    {
        fAlpha = fMaxAlpha;
    }

    fAlpha = max(0.0f, min(fAlpha, fMaxAlpha));
}
