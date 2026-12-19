/*

File name: bs_tear.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_tear.h"
#include "bs_geometry.h"
#include "bs_texgen.h"

float InterpFloats_Linear(float f0, float f1, float blend);
float InterpFloats_Quadratic(float f0, float f1, float blend);
float InterpFloats_InvQuadratic(float f0, float f1, float blend);
float InterpFloats_InvPow(float f0, float f1, float blend);
float InterpFloats_Pow(float f0, float f1, float blend);
float InterpFloats_InvPow_reversed(float f0, float f1, float blend);

// The tear is four quadrants around "origin", each made of a top, mid and low strip.
void BsTear::create()
{
    D3DVECTOR origin, v0, v1, v2, v3;
    D3DCOLORVALUE c0, c1, c2, c3;

    CreateGlowTexture(128, 128, 0xffa0a0a0, 0, 0, &Tex);
    Set(&origin, 0.0f, 40.3f, 0.1925f);

    // Bottom
    Set(&v0,  0.131f, 40.3f, 0.065f);
    Set(&v1, -0.131f, 40.3f, 0.065f);
    v2 = origin;
    createTopMesh(0, 20, InterpFloats_InvPow, InterpFloats_InvPow, v0, v1, v2, false);

    v0 = origin;
    Set(&v1, -0.131f, 40.3f, 0.065f);
    Set(&v2,  0.0f,   40.3f, 0.18249999f);
    Set(&v3, -0.12f,  40.3f, 0.065f);
    Set(&c0, 0.2941f, 0.3528f, 0.2706f, 1.0f);
    Set(&c1, 0.3516f, 0.6215f, 0.2902f, 1.0f);
    c2 = c0;
    c3 = c1;
    createMidMesh(0, 20, InterpFloats_InvPow_reversed, InterpFloats_Linear, v0, v1, v2, v3, c0, c1, c2, c3);

    v0 = v2;
    Set(&v1, -0.12f, 40.3f, 0.065f);
    v2.z = v0.z - 0.05f;
    Set(&v3, -0.12f, 40.3f, 0.065f);
    Set(&c0, 0.6392f, 0.8235f, 0.0392f, 1.0f);
    Set(&c1, 0.259f,  0.4902f, 0.0588f, 1.0f);
    Set(&c2, 0.6392f, 0.8235f, 0.0392f, 1.0f);
    Set(&c3, 0.6392f, 0.8274f, 0.0588f, 1.0f);
    createLowMesh(0, 20, InterpFloats_InvPow_reversed, InterpFloats_InvQuadratic, v0, v1, v2, v3, c0, c1, c2, c3);

    // Left
    Set(&v0, -0.131f, 40.3f, 0.065f);
    Set(&v1, -0.12f,  40.3f, 0.28f);
    v2 = origin;
    createTopMesh(1, 20, InterpFloats_Pow, InterpFloats_InvPow, v0, v1, v2, false);

    v0 = origin;
    Set(&v1, -0.12f, 40.3f, 0.28f);
    Set(&v2,  0.0f,  40.3f, 0.18249999f);
    Set(&v3, -0.12f, 40.3f, 0.27f);
    Set(&c0, 0.04f,  0.0667f, 0.04f, 1.0f);
    Set(&c1, 0.263f, 0.4706f, 0.2667f, 1.0f);
    c2 = c0;
    c3 = c1;
    createMidMesh(1, 20, InterpFloats_InvPow_reversed, InterpFloats_Quadratic, v0, v1, v2, v3, c0, c1, c2, c3);

    v0 = v2;
    Set(&v1, -0.12f, 40.3f, 0.27f);
    v2.z = v0.z - 0.1f;
    Set(&v3, -0.12f, 40.3f, 0.17f);
    Set(&c0, 0.5765f, 0.8304f, 0.1647f, 1.0f);
    Set(&c1, 0.357f,  0.8206f, 0.0941f, 1.0f);
    Set(&c2, 0.896f,  0.9223f, 0.0157f, 1.0f);
    Set(&c3, 0.8804f, 0.9245f, 0.004f, 1.0f);
    createLowMesh(1, 20, InterpFloats_InvPow_reversed, InterpFloats_InvQuadratic, v0, v1, v2, v3, c0, c1, c2, c3);

    // Top
    Set(&v0,  0.12f, 40.3f, 0.28f);
    Set(&v1, -0.12f, 40.3f, 0.28f);
    v2 = origin;
    createTopMesh(2, 20, InterpFloats_Pow, InterpFloats_Pow, v0, v1, v2, true);

    v0 = origin;
    Set(&v1, 0.12f, 40.3f, 0.28f);
    Set(&v2, 0.0f,  40.3f, 0.18249999f);
    Set(&v3, 0.12f, 40.3f, 0.27f);
    Set(&c0, 0.04f,  0.0667f, 0.04f, 1.0f);
    Set(&c1, 0.263f, 0.4706f, 0.2667f, 1.0f);
    c2 = c0;
    c3 = c1;
    createMidMesh(2, 20, InterpFloats_InvPow_reversed, InterpFloats_Quadratic, v0, v1, v2, v3, c0, c1, c2, c3);

    v0 = v2;
    Set(&v1, 0.12f, 40.3f, 0.27f);
    v2.z = v0.z - 0.1f;
    Set(&v3, 0.12f, 40.3f, 0.17f);
    Set(&c0, 0.5569f, 0.7451f, 0.0784f, 1.0f);
    Set(&c1, 0.2039f, 0.451f,  0.102f, 1.0f);
    Set(&c2, 0.8216f, 0.9227f, 0.0f, 1.0f);
    Set(&c3, 0.8333f, 0.9f,    0.0f, 1.0f);
    createLowMesh(2, 20, InterpFloats_InvPow_reversed, InterpFloats_InvQuadratic, v0, v1, v2, v3, c0, c1, c2, c3);

    // Right
    Set(&v0, 0.131f, 40.3f, 0.065f);
    Set(&v1, 0.12f,  40.3f, 0.28f);
    v2 = origin;
    createTopMesh(3, 20, InterpFloats_Pow, InterpFloats_InvPow, v0, v1, v2, true);

    v0 = origin;
    Set(&v1, 0.131f, 40.3f, 0.065f);
    Set(&v2, 0.0f,   40.3f, 0.18249999f);
    Set(&v3, 0.12f,  40.3f, 0.065f);
    Set(&c0, 0.2941f, 0.3528f, 0.2706f, 1.0f);
    Set(&c1, 0.3516f, 0.6215f, 0.2902f, 1.0f);
    c2 = c0;
    c3 = c1;
    createMidMesh(3, 20, InterpFloats_InvPow_reversed, InterpFloats_InvQuadratic, v0, v1, v2, v3, c0, c1, c2, c3);

    v0 = v2;
    Set(&v1, 0.12f, 40.3f, 0.065f);
    v2.z = v0.z - 0.05f;
    Set(&v3, 0.12f, 40.3f, 0.065f);
    Set(&c0, 0.6392f, 0.8235f, 0.0392f, 1.0f);
    Set(&c1, 0.259f,  0.4902f, 0.0588f, 1.0f);
    Set(&c2, 0.6392f, 0.8235f, 0.0392f, 1.0f);
    Set(&c3, 0.6392f, 0.8274f, 0.0588f, 1.0f);
    createLowMesh(3, 20, InterpFloats_InvPow_reversed, InterpFloats_Linear, v0, v1, v2, v3, c0, c1, c2, c3);

    init();
}

void BsTear::init()
{
    Set(&vBlendPos[0],  0.0f,   0.0f, -0.032f);
    Set(&vBlendPos[1], -0.034f, 0.0f,  0.0005f);
    Set(&vBlendPos[2],  0.0f,   0.0f,  0.029f);
    Set(&vBlendPos[3],  0.034f, 0.0f,  0.0005f);

    for (int i = 0; i < 4; i++)
        SetIdentity(&matBlend[i]);

    fTime = 0.0f;
}

void BsTear::render()
{
    D3DMATRIX otw;

    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    gpd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    gpd3dDev->SetRenderState(D3DRS_ZENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, FALSE);
    gpd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_REPLACE);
    gpd3dDev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_1WEIGHTS);
    gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, (DWORD)(int)(fAlpha * 255.0f) << 24);

    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

    SetIdentity(&otw);
    gpd3dDev->SetTransform(D3DTS_WORLD, &otw);

    gpd3dDev->SetRenderState(D3DRS_STENCILREF, 16);
    gpd3dDev->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
    drawTopLayer();

    gpd3dDev->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_NOTEQUAL);
    drawMidLayer();
    drawLowLayer();

    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_ZENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, TRUE);
    gpd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
}

void BsTear::advanceTime(float ftime_elapsed)
{
    fTime = ftime_elapsed;

    if (ftime_elapsed < 5.8f)
    {
        fLightAlpha = 0.0f;
        fAlpha = 0.0f;
        return;
    }

    float t = Saturate((ftime_elapsed - 5.8f) * (1.0f / 0.75f));

    for (int i = 0; i < 4; i++)
    {
        matBlend[i]._41 = t * vBlendPos[i].x;
        matBlend[i]._42 = t * vBlendPos[i].y;
        matBlend[i]._43 = t * vBlendPos[i].z;
    }

    fAlpha      = Saturate((fTime - 5.8f) * 0.5f);
    fLightAlpha = Saturate((fTime - 7.0f) * 0.4f) * 0.75f;
}

void BsTear::createTopMesh(int id, int nverts_edge,
                           float (*pfn_weight_right)(float, float, float),
                           float (*pfn_weight_left)(float, float, float),
                           const D3DVECTOR& v0, const D3DVECTOR& v1, const D3DVECTOR& v2, bool btex)
{
    BsMesh* pmesh = &TopMeshes[id];
    D3DVECTOR v0v2, v1v2;
    float* pf;

    pmesh->dwFVF    = D3DFVF_XYZB1 | (btex ? D3DFVF_TEX1 : 0);
    pmesh->nStride  = Stride_FVF(pmesh->dwFVF);
    pmesh->nVts     = nverts_edge * 2;
    pmesh->primType = D3DPT_TRIANGLESTRIP;

    Sub(v2, v0, &v0v2);
    Sub(v2, v1, &v1v2);

    pf = (float*)MemAllocContiguous(pmesh->nVts * pmesh->nStride, 4);
    ASSERT(TopMeshes[id].VB.Data == 0);
    pmesh->VB.Common = 1;
    pmesh->VB.Register(pf);

    float oo_nverts_edge_mo = 1.0f / (float)(nverts_edge - 1);

    for (int v = 0; v < nverts_edge; v++)
    {
        float norm_dist = (float)v * oo_nverts_edge_mo;

        *pf++ = v0v2.x * norm_dist + v0.x;
        *pf++ = v0v2.y * norm_dist + v0.y;
        *pf++ = v0v2.z * norm_dist + v0.z;
        *pf++ = pfn_weight_right(1.0f, 0.0f, norm_dist);
        if (pmesh->dwFVF & D3DFVF_TEX1)
        {
            float tu = 1.0f - norm_dist * 0.5f;

            *pf++ = tu;
            *pf++ = tu;
        }

        *pf++ = v1v2.x * norm_dist + v1.x;
        *pf++ = v1v2.y * norm_dist + v1.y;
        *pf++ = v1v2.z * norm_dist + v1.z;
        *pf++ = pfn_weight_left(1.0f, 0.0f, norm_dist);
        if (pmesh->dwFVF & D3DFVF_TEX1)
        {
            float tu = norm_dist * 0.5f;

            *pf++ = tu;
            *pf++ = 1.0f - tu;
        }
    }
}

static DWORD PackColor(float r, float g, float b)
{
    return 0xff000000 |
           (((DWORD)(int)(r * 255.0f) & 0xff) << 16) |
           (((DWORD)(int)(g * 255.0f) & 0xff) << 8) |
            ((DWORD)(int)(b * 255.0f) & 0xff);
}

void BsTear::createMidMesh(int id, int nverts_edge,
                           float (*pfn_weight)(float, float, float),
                           float (*pfn_color)(float, float, float),
                           const D3DVECTOR& v0, const D3DVECTOR& v1, const D3DVECTOR& v2, const D3DVECTOR& v3,
                           const D3DCOLORVALUE& c0, const D3DCOLORVALUE& c1,
                           const D3DCOLORVALUE& c2, const D3DCOLORVALUE& c3)
{
    BsMesh* pmesh = &MidMeshes[id];
    D3DVECTOR v0v1, v2v3;
    float* pf;

    pmesh->dwFVF    = D3DFVF_XYZB1 | D3DFVF_DIFFUSE;
    pmesh->nStride  = Stride_FVF(pmesh->dwFVF);
    pmesh->nVts     = nverts_edge * 2;
    pmesh->primType = D3DPT_TRIANGLESTRIP;

    Sub(v1, v0, &v0v1);
    Sub(v3, v2, &v2v3);

    pf = (float*)MemAllocContiguous(pmesh->nVts * pmesh->nStride, 4);
    ASSERT(MidMeshes[id].VB.Data == 0);
    pmesh->VB.Common = 1;
    pmesh->VB.Register(pf);

    float oo_nverts_edge_mo = 1.0f / (float)(nverts_edge - 1);

    for (int v = 0; v < nverts_edge; v++)
    {
        float norm_dist = (float)v * oo_nverts_edge_mo;
        float r, g, b;

        *pf++ = v0v1.x * norm_dist + v0.x;
        *pf++ = v0v1.y * norm_dist + v0.y;
        *pf++ = v0v1.z * norm_dist + v0.z;
        *pf++ = pfn_weight(1.0f, 0.0f, norm_dist);
        r = pfn_color(c1.r, c0.r, norm_dist);
        g = pfn_color(c1.g, c0.g, norm_dist);
        b = pfn_color(c1.b, c0.b, norm_dist);
        *(DWORD*)pf++ = PackColor(r, g, b);

        *pf++ = v2v3.x * norm_dist + v2.x;
        *pf++ = v2v3.y * norm_dist + v2.y;
        *pf++ = v2v3.z * norm_dist + v2.z;
        *pf++ = pfn_weight(1.0f, 0.0f, norm_dist);
        r = pfn_color(c3.r, c2.r, norm_dist);
        g = pfn_color(c3.g, c2.g, norm_dist);
        b = pfn_color(c3.b, c2.b, norm_dist);
        *(DWORD*)pf++ = PackColor(r, g, b);
    }
}

// Same as createMidMesh, except that the color endpoints are swapped.
void BsTear::createLowMesh(int id, int nverts_edge,
                           float (*pfn_weight)(float, float, float),
                           float (*pfn_color)(float, float, float),
                           const D3DVECTOR& v0, const D3DVECTOR& v1, const D3DVECTOR& v2, const D3DVECTOR& v3,
                           const D3DCOLORVALUE& c0, const D3DCOLORVALUE& c1,
                           const D3DCOLORVALUE& c2, const D3DCOLORVALUE& c3)
{
    BsMesh* pmesh = &LowMeshes[id];
    D3DVECTOR v0v1, v2v3;
    float* pf;

    pmesh->dwFVF    = D3DFVF_XYZB1 | D3DFVF_DIFFUSE;
    pmesh->nStride  = Stride_FVF(pmesh->dwFVF);
    pmesh->nVts     = nverts_edge * 2;
    pmesh->primType = D3DPT_TRIANGLESTRIP;

    Sub(v1, v0, &v0v1);
    Sub(v3, v2, &v2v3);

    pf = (float*)MemAllocContiguous(pmesh->nVts * pmesh->nStride, 4);
    ASSERT(LowMeshes[id].VB.Data == 0);
    pmesh->VB.Common = 1;
    pmesh->VB.Register(pf);

    float oo_nverts_edge_mo = 1.0f / (float)(nverts_edge - 1);

    for (int v = 0; v < nverts_edge; v++)
    {
        float norm_dist = (float)v * oo_nverts_edge_mo;
        float r, g, b;

        *pf++ = v0v1.x * norm_dist + v0.x;
        *pf++ = v0v1.y * norm_dist + v0.y;
        *pf++ = v0v1.z * norm_dist + v0.z;
        *pf++ = pfn_weight(1.0f, 0.0f, norm_dist);
        r = pfn_color(c0.r, c1.r, norm_dist);
        g = pfn_color(c0.g, c1.g, norm_dist);
        b = pfn_color(c0.b, c1.b, norm_dist);
        *(DWORD*)pf++ = PackColor(r, g, b);

        *pf++ = v2v3.x * norm_dist + v2.x;
        *pf++ = v2v3.y * norm_dist + v2.y;
        *pf++ = v2v3.z * norm_dist + v2.z;
        *pf++ = pfn_weight(1.0f, 0.0f, norm_dist);
        r = pfn_color(c2.r, c3.r, norm_dist);
        g = pfn_color(c2.g, c3.g, norm_dist);
        b = pfn_color(c2.b, c3.b, norm_dist);
        *(DWORD*)pf++ = PackColor(r, g, b);
    }
}

void BsTear::drawTopLayer()
{
    for (int i = 0; i < 4; i++)
    {
        gpd3dDev->SetTransform(D3DTS_WORLD1, &matBlend[i]);

        gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
        TopMeshes[i].render();

        if (TopMeshes[i].dwFVF & D3DFVF_TEX1)
        {
            // Second pass: the light sheen.
            gpd3dDev->SetTexture(0, &Tex);
            gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, (DWORD)(int)(fLightAlpha * 255.0f) << 24);
            gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
            gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
            gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
            gpd3dDev->SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
            gpd3dDev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            gpd3dDev->SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
            gpd3dDev->SetTextureStageState(1, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
            TopMeshes[i].render();

            gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, (DWORD)(int)(fAlpha * 255.0f) << 24);
            gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
            gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
            gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        }
    }
}

void BsTear::drawMidLayer()
{
    int blend_ids[4] = { 1, 2, 2, 3 };

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);

    for (int i = 0; i < 4; i++)
    {
        gpd3dDev->SetTransform(D3DTS_WORLD1, &matBlend[blend_ids[i]]);
        MidMeshes[i].render();
    }
}

void BsTear::drawLowLayer()
{
    int blend_ids[4] = { 1, 2, 2, 3 };
    int ids[4] = { 0, 1, 3, 2 };

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);

    for (int i = 0; i < 4; i++)
    {
        gpd3dDev->SetTransform(D3DTS_WORLD1, &matBlend[blend_ids[ids[i]]]);
        LowMeshes[ids[i]].render();
    }
}

float InterpFloats_Linear(float f0, float f1, float blend)
{
    return f0 * blend + (1.0f - blend) * f1;
}

float InterpFloats_Quadratic(float f0, float f1, float blend)
{
    blend = blend * blend;
    return f0 * blend + (1.0f - blend) * f1;
}

float InterpFloats_InvQuadratic(float f0, float f1, float blend)
{
    blend = blend + blend - blend * blend;
    return f0 * blend + (1.0f - blend) * f1;
}

// Note: these weight f1 by "blend", the opposite of the functions above.
float InterpFloats_InvPow(float f0, float f1, float blend)
{
    blend = 1.0f - fast_pow(1.0f - blend, 1.5f);
    return (1.0f - blend) * f0 + blend * f1;
}

float InterpFloats_Pow(float f0, float f1, float blend)
{
    blend = fast_pow(blend, 1.5f);
    return (1.0f - blend) * f0 + blend * f1;
}

float InterpFloats_InvPow_reversed(float f0, float f1, float blend)
{
    return InterpFloats_InvPow(f1, f0, blend);
}
