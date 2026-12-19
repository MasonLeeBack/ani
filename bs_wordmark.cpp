/*

File name: bs_wordmark.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_app.h"
#include "bs_geometry.h"
#include "bs_texgen.h"
#include "bs_prand.h"
#include "logo_geometry.h"
#include "tm_pixels.h"

#define LOGO_NUM_NORMALS    2214
#define LOGO_NUM_VERTS      1508
#define LOGO_NUM_INDICES    3876
#define LOGO_FRONT_Z        0.0152457f      // z of the front face of the logo
#define LOGO_EXTRUDE_DIST   0.0068f

extern BsApp gBsApp;

xboxlogo_vertex* LogoFull_0_verts;
WORD* LogoFull_0_indices;

//
// Geometry
//

void extendPrecision(short* source, float* dest, int count, float scale, float offset)
{
    float ooscale = 1.0f / scale;

    for (int i = 0; i < count; i++)
        dest[i] = (float)source[i] * ooscale + offset;
}

void BsWordMark::uncompress()
{
    float* pUNorm;
    int i;

    // logo_normals holds 2214 floats (738 vectors), yet the original both
    // allocates and normalizes 2214 vectors. Harmless, and kept as is.
    pUNorm = (float*)MemAlloc(LOGO_NUM_NORMALS * sizeof(D3DVECTOR));
    extendPrecision((short*)logo_normals, pUNorm, LOGO_NUM_NORMALS, 32750.0f, 0.0f);
    for (i = 0; i < LOGO_NUM_NORMALS; i++)
        Normalize((D3DVECTOR*)pUNorm + i);

    LogoFull_0_verts = (xboxlogo_vertex*)MemAlloc(LOGO_NUM_VERTS * sizeof(xboxlogo_vertex));
    for (i = 0; i < LOGO_NUM_VERTS; i++)
    {
        short* pc = (short*)&LogoFull_0_vertsC[i * 4];

        extendPrecision(pc, &LogoFull_0_verts[i].x, 3, 88877.67f, 0.184242f);
        *(D3DVECTOR*)&LogoFull_0_verts[i].nx = ((D3DVECTOR*)pUNorm)[pc[3]];
    }

    LogoFull_0_indices = (WORD*)MemAlloc(LOGO_NUM_INDICES * sizeof(WORD));
    LogoFull_0_indices[0] = (WORD)LogoFull_0_indicesC[0];
    for (i = 1; i < LOGO_NUM_INDICES; i++)
        LogoFull_0_indices[i] = (WORD)(LogoFull_0_indices[i - 1] - LogoFull_0_indicesC[i]);
}

static WORD AddLogoVert(D3DVECTOR* pVerts, BsMesh* pmesh, WORD id)
{
    pVerts[pmesh->nVts] = *(D3DVECTOR*)&LogoFull_0_verts[id].x;
    return (WORD)pmesh->nVts++;
}

static void CreateQuadMesh(BsMesh* pmesh, DWORD fvf, float width, float height, const D3DVECTOR& origin)
{
    pmesh->dwFVF    = fvf;
    pmesh->nStride  = Stride_FVF(fvf);
    pmesh->nVts     = 4;
    pmesh->primType = D3DPT_TRIANGLEFAN;
    CreateQuad_Fan(width, height, origin, &pmesh->VB, fvf, false);
}

void BsWordMark::create()
{
    D3DVECTOR origin;
    D3DVECTOR* pFlatVerts;
    D3DVECTOR* pWireVerts;
    WORD* pFlatIds;
    WORD* pWireIds;
    WORD* pFulltoFlat;
    WORD* pFulltoWire;
    DWORD* ptexdata;
    BYTE* pBits;
    int i;

    dwAmbient = 0xff404040;

    d3dLight.Type = D3DLIGHT_DIRECTIONAL;
    Set(&d3dLight.Diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    Set(&d3dLight.Specular, 0.9f, 0.9f, 0.9f, 1.0f);
    Set(&d3dLight.Ambient, 0.5f, 0.5f, 0.5f, 1.0f);
    Set(&d3dLight.Direction, 0.0f, 1.0f, -1.0f);

    Set(&d3dMaterial.Diffuse, 0.75f, 0.75f, 0.75f, 1.0f);
    Set(&d3dMaterial.Ambient, 0.45f, 0.45f, 0.45f, 1.0f);
    Set(&d3dMaterial.Specular, 1.0f, 1.0f, 1.0f, 1.0f);
    d3dMaterial.Power = 100.0f;

    uncompress();

    //
    // Textures
    //
    ptexdata = CreatePlasmaData(64, 1200, 0xbabefade, 0x3fff3f, 0x3fff3f, true, 255, 20);
    CubeTex.Common = 0x00840001;
    CubeTex.Format = 0x0661062e;        // 64x64 swizzled A8R8G8B8 cube map
    pBits = (BYTE*)MemAllocContiguous(6 * 0x4000, 128);
    CubeTex.Register(pBits);
    pBits = (BYTE*)WRITE_COMBINED(pBits);
    for (i = 0; i < 6; i++)
    {
        XGSwizzleRect(ptexdata, 0, NULL, pBits, 64, 64, NULL, 4);
        pBits += 0x4000;
    }

    CreateAlphaCircleTexture(1500, 0xf00dd00d, &CircTex);

    TradeMarkTex.Common = 0x00840001;
    TradeMarkTex.Format = 0x0441062a;   // 16x16 swizzled A8R8G8B8
    pBits = (BYTE*)MemAllocContiguous(16 * 16 * 4, 128);
    TradeMarkTex.Register(pBits);
    XGSwizzleRect(tm_pixels, 0, NULL, (BYTE*)WRITE_COMBINED(pBits), 16, 16, NULL, 4);

    //
    // Simple quads
    //
    Set(&origin, 0.0f, 0.0f, 0.0f);
    CreateQuadMesh(&SparkMesh,       D3DFVF_XYZ | D3DFVF_TEX1, 0.0032f, 0.0032f, origin);
    CreateQuadMesh(&ScanMesh,        D3DFVF_XYZ | D3DFVF_TEX1, 0.02f,   0.14f,   origin);
    CreateQuadMesh(&HaloMesh,        D3DFVF_XYZ | D3DFVF_TEX1, 1.0f,    0.5f,    origin);
    CreateQuadMesh(&GlimmerMesh,     D3DFVF_XYZ | D3DFVF_TEX1, 0.05f,   0.1f,    origin);
    CreateQuadMesh(&WireStencilMesh, D3DFVF_XYZ,               0.0325f, 0.15f,   origin);
    CreateQuadMesh(&FlatStencilMesh, D3DFVF_XYZ,               0.5f,    0.15f,   origin);
    CreateQuadMesh(&TradeMarkMesh,   D3DFVF_XYZ | D3DFVF_TEX1, 0.08f,   0.08f,   origin);

    //
    // Full logo
    //
    LogoFullMesh.dwFVF    = D3DFVF_XYZ | D3DFVF_NORMAL;
    LogoFullMesh.nStride  = Stride_FVF(LogoFullMesh.dwFVF);
    LogoFullMesh.primType = D3DPT_TRIANGLELIST;
    LogoFullMesh.nVts     = LOGO_NUM_VERTS;
    pBits = (BYTE*)MemAllocContiguous(LOGO_NUM_VERTS * sizeof(xboxlogo_vertex), 4);
    ASSERT(LogoFullMesh.VB.Data == 0);
    LogoFullMesh.VB.Common = 1;
    LogoFullMesh.VB.Register(pBits);
    memcpy(pBits, LogoFull_0_verts, LOGO_NUM_VERTS * sizeof(xboxlogo_vertex));
    LogoFullMesh.nIds     = LOGO_NUM_INDICES;
    LogoFullMesh.pIndices = LogoFull_0_indices;

    //
    // Derive the flat (front facing triangles) and wire (front face outline)
    // logos. The meshes' nVts and nIds start out zeroed with gBsApp.
    //
    pFlatVerts  = (D3DVECTOR*)MemAllocContiguous(LogoFullMesh.nVts * sizeof(D3DVECTOR), 4);
    pWireVerts  = (D3DVECTOR*)MemAllocContiguous(LogoFullMesh.nVts * sizeof(D3DVECTOR), 4);
    pFlatIds    = (WORD*)MemAlloc(LOGO_NUM_INDICES * sizeof(WORD));
    pWireIds    = (WORD*)MemAlloc(LOGO_NUM_INDICES * sizeof(WORD));
    pFulltoFlat = (WORD*)MemAlloc(LOGO_NUM_INDICES * sizeof(WORD));
    pFulltoWire = (WORD*)MemAlloc(LOGO_NUM_INDICES * sizeof(WORD));
    memset(pFulltoFlat, 0xff, LOGO_NUM_INDICES * sizeof(WORD));
    memset(pFulltoWire, 0xff, LOGO_NUM_INDICES * sizeof(WORD));

    for (i = 0; i < LOGO_NUM_INDICES; i += 3)
    {
        WORD id0 = LogoFull_0_indices[i];
        WORD id1 = LogoFull_0_indices[i + 1];
        WORD id2 = LogoFull_0_indices[i + 2];
        xboxlogo_vertex* p0 = &LogoFull_0_verts[id0];
        xboxlogo_vertex* p1 = &LogoFull_0_verts[id1];
        xboxlogo_vertex* p2 = &LogoFull_0_verts[id2];
        D3DVECTOR v0, v1, norm;

        Set(&v0, p1->x - p0->x, p1->y - p0->y, p1->z - p0->z);
        Set(&v1, p2->x - p1->x, p2->y - p1->y, p2->z - p1->z);
        Cross(v0, v1, &norm);

        if (norm.z == 0.0f)
        {
            // A side triangle: emit the edges that lie on the front face.
            WORD _id0, _id1, _id2;
            DWORD dw = 0;

            if (IsEq(p0->z, LOGO_FRONT_Z)) dw |= 1;
            if (IsEq(p1->z, LOGO_FRONT_Z)) dw |= 2;
            if (IsEq(p2->z, LOGO_FRONT_Z)) dw |= 4;

            _id0 = pFulltoWire[id0];
            _id1 = pFulltoWire[id1];
            _id2 = pFulltoWire[id2];

            if ((dw & 3) == 3)
            {
                if (_id0 == 0xffff) pFulltoWire[id0] = _id0 = AddLogoVert(pWireVerts, &LogoWireMesh, id0);
                if (_id1 == 0xffff) pFulltoWire[id1] = _id1 = AddLogoVert(pWireVerts, &LogoWireMesh, id1);
                pWireIds[LogoWireMesh.nIds++] = _id0;
                pWireIds[LogoWireMesh.nIds++] = _id1;
            }

            // The original really does store id1/id2 into id0's slot below. It only
            // costs some vertex sharing.
            if ((dw & 5) == 5)
            {
                if (_id0 == 0xffff) pFulltoWire[id0] = _id0 = AddLogoVert(pWireVerts, &LogoWireMesh, id0);
                if (_id2 == 0xffff) pFulltoWire[id0] = _id2 = AddLogoVert(pWireVerts, &LogoWireMesh, id2);
                pWireIds[LogoWireMesh.nIds++] = _id0;
                pWireIds[LogoWireMesh.nIds++] = _id2;
            }
            if ((dw & 6) == 6)
            {
                if (_id1 == 0xffff) pFulltoWire[id0] = _id1 = AddLogoVert(pWireVerts, &LogoWireMesh, id1);
                if (_id2 == 0xffff) pFulltoWire[id0] = _id2 = AddLogoVert(pWireVerts, &LogoWireMesh, id2);
                pWireIds[LogoWireMesh.nIds++] = _id1;
                pWireIds[LogoWireMesh.nIds++] = _id2;
            }
        }
        else if (norm.z > 0.0f)
        {
            WORD _id0 = pFulltoFlat[id0];
            WORD _id1 = pFulltoFlat[id1];
            WORD _id2 = pFulltoFlat[id2];

            if (_id0 == 0xffff) pFulltoFlat[id0] = _id0 = AddLogoVert(pFlatVerts, &LogoFlatMesh, id0);
            if (_id1 == 0xffff) pFulltoFlat[id1] = _id1 = AddLogoVert(pFlatVerts, &LogoFlatMesh, id1);
            if (_id2 == 0xffff) pFulltoFlat[id2] = _id2 = AddLogoVert(pFlatVerts, &LogoFlatMesh, id2);
            pFlatIds[LogoFlatMesh.nIds++] = _id0;
            pFlatIds[LogoFlatMesh.nIds++] = _id1;
            pFlatIds[LogoFlatMesh.nIds++] = _id2;
        }
    }

    LogoWireMesh.dwFVF    = D3DFVF_XYZ;
    LogoWireMesh.nStride  = Stride_FVF(LogoWireMesh.dwFVF);
    LogoWireMesh.primType = D3DPT_LINELIST;
    ASSERT(LogoWireMesh.VB.Data == 0);
    LogoWireMesh.VB.Common = 1;
    LogoWireMesh.VB.Register(pWireVerts);
    LogoWireMesh.pIndices = pWireIds;

    LogoFlatMesh.dwFVF    = D3DFVF_XYZ;
    LogoFlatMesh.nStride  = Stride_FVF(LogoFlatMesh.dwFVF);
    LogoFlatMesh.primType = D3DPT_TRIANGLELIST;
    ASSERT(LogoFlatMesh.VB.Data == 0);
    LogoFlatMesh.VB.Common = 1;
    LogoFlatMesh.VB.Register(pFlatVerts);
    LogoFlatMesh.pIndices = pFlatIds;

    buildExtrusion();
    init();
}

struct _edge {
    D3DVECTOR   norm;
    WORD        v0;
    WORD        v0_ext;
    WORD        v1;
    WORD        v1_ext;
};

struct _vertex {
    D3DVECTOR   pt;
    float       fAlpha;
    int         nEdgeCount;
    WORD        e[2];
};

// Looks up (or adds) the extrusion vertex for a logo vertex, and records the
// edge on it. This is expanded inline six times in the original.
static WORD AddEdgeVert(_vertex* pverts, int* pnverts, WORD* pFulltoExt, WORD id, int nedges)
{
    WORD _id = pFulltoExt[id];

    if (_id == 0xffff)
    {
        D3DVECTOR logoVert = *(D3DVECTOR*)&LogoFull_0_verts[id].x;
        int v;

        for (v = 0; v < *pnverts; v++)
        {
            if (PtsEq(pverts[v].pt, logoVert))
                break;
        }
        if (v == *pnverts)
        {
            pverts[v].pt = logoVert;
            (*pnverts)++;
        }
        pFulltoExt[id] = _id = (WORD)v;
    }

    WORD _ec = (WORD)pverts[_id].nEdgeCount;
    ASSERT(_ec < 2);
    pverts[_id].e[_ec] = (WORD)nedges;
    pverts[_id].nEdgeCount++;

    return _id;
}

// Builds a transparent-edged skirt around the outline of the logo.
//
// In this build MemAlloc returns zeroed memory, and nothing ever sets v0_ext,
// v1_ext to invalidId or fAlpha to 1. So the two "== invalidId" blocks below never
// run, every quad collapses onto vertex 0, and all colors get zero alpha.
void BsWordMark::buildExtrusion()
{
    const WORD invalidId = 0xffff;
    _edge* pedges = (_edge*)MemAlloc(LOGO_NUM_INDICES * sizeof(_edge));
    _vertex* pverts = (_vertex*)MemAlloc(LOGO_NUM_VERTS * 2 * sizeof(_vertex));
    WORD* pFulltoExt = (WORD*)MemAlloc(LOGO_NUM_VERTS * sizeof(WORD));
    int nverts = 0, nedges = 0;
    int i, e;

    memset(pFulltoExt, 0xff, LOGO_NUM_VERTS * sizeof(WORD));

    LogoExtrusionMesh.dwFVF    = D3DFVF_XYZ | D3DFVF_DIFFUSE;
    LogoExtrusionMesh.nStride  = Stride_FVF(LogoExtrusionMesh.dwFVF);
    LogoExtrusionMesh.primType = D3DPT_TRIANGLELIST;

    for (i = 0; i < LOGO_NUM_INDICES; i += 3)
    {
        static const int corner[3][2] = { { 0, 1 }, { 1, 2 }, { 2, 0 } };
        WORD id[3];
        xboxlogo_vertex* p[3];
        D3DVECTOR v0, v1, norm;
        int edgebits = 0, k;

        for (k = 0; k < 3; k++)
        {
            id[k] = LogoFull_0_indices[i + k];
            p[k] = &LogoFull_0_verts[id[k]];
            if (IsEq(p[k]->z, LOGO_FRONT_Z))
                edgebits |= 1 << k;
        }

        Set(&v0, p[1]->x - p[0]->x, p[1]->y - p[0]->y, p[1]->z - p[0]->z);
        Set(&v1, p[2]->x - p[1]->x, p[2]->y - p[1]->y, p[2]->z - p[1]->z);
        Cross(v0, v1, &norm);
        Normalize(&norm);

        if (!IsEq(norm.z, 0.0f))
            continue;

        for (k = 0; k < 3; k++)
        {
            int mask = (1 << corner[k][0]) | (1 << corner[k][1]);

            if ((edgebits & mask) != mask)
                continue;

            pedges[nedges].norm = norm;
            pedges[nedges].v0 = AddEdgeVert(pverts, &nverts, pFulltoExt, id[corner[k][0]], nedges);
            pedges[nedges].v1 = AddEdgeVert(pverts, &nverts, pFulltoExt, id[corner[k][1]], nedges);
            nedges++;
        }
    }

    // Push every outline vertex outwards along the sum of its two edge normals.
    for (e = 0; e < nedges; e++)
    {
        WORD v0 = pedges[e].v0;
        WORD v1 = pedges[e].v1;
        WORD e0, e1;
        D3DVECTOR v;

        ASSERT(v0 != invalidId && v1 != invalidId);

        e0 = pverts[v0].e[0];
        e1 = pverts[v0].e[1];
        ASSERT(e0 != invalidId && e1 != invalidId && pverts[v0].nEdgeCount==2);
        ASSERT(e0 == e || e1 == e);

        if (pedges[e].v0_ext == invalidId)
        {
            Set(&v, pedges[e0].norm.x + pedges[e1].norm.x,
                    pedges[e0].norm.y + pedges[e1].norm.y,
                    pedges[e0].norm.y + pedges[e1].norm.z);     // sic: norm.y
            Normalize(&v);
            Scale(&v, LOGO_EXTRUDE_DIST);
            Add(v, pverts[v0].pt, &pverts[nverts].pt);
            pverts[nverts].fAlpha = 0.0f;

            if (v0 == pedges[e0].v0) pedges[e0].v0_ext = (WORD)nverts; else pedges[e0].v1_ext = (WORD)nverts;
            if (v0 == pedges[e1].v0) pedges[e1].v0_ext = (WORD)nverts; else pedges[e1].v1_ext = (WORD)nverts;
            nverts++;
        }

        e0 = pverts[v1].e[0];
        e1 = pverts[v1].e[1];
        ASSERT(e0 != invalidId && e1 != invalidId && pverts[v0].nEdgeCount==2);
        ASSERT(e0 == e || e1 == e);

        if (pedges[e].v1_ext == invalidId)
        {
            Set(&v, pedges[e0].norm.x + pedges[e1].norm.x,
                    pedges[e0].norm.y + pedges[e1].norm.y,
                    pedges[e0].norm.y + pedges[e1].norm.z);     // sic: norm.y
            Normalize(&v);
            Scale(&v, LOGO_EXTRUDE_DIST);
            Add(v, pverts[v1].pt, &pverts[nverts].pt);
            pverts[nverts].fAlpha = 0.0f;

            if (v1 == pedges[e0].v0) pedges[e0].v0_ext = (WORD)nverts; else pedges[e0].v1_ext = (WORD)nverts;
            if (v1 == pedges[e1].v0) pedges[e1].v0_ext = (WORD)nverts; else pedges[e1].v1_ext = (WORD)nverts;
            nverts++;
        }
    }

    LogoExtrusionMesh.nVts = nverts;
    float* pf = (float*)MemAllocContiguous(LogoExtrusionMesh.nStride * nverts, 4);
    ASSERT(LogoExtrusionMesh.VB.Data == 0);
    LogoExtrusionMesh.VB.Common = 1;
    LogoExtrusionMesh.VB.Register(pf);

    for (i = 0; i < nverts; i++)
    {
        *pf++ = pverts[i].pt.x;
        *pf++ = pverts[i].pt.y;
        *pf++ = pverts[i].pt.z;
        if (pverts[i].fAlpha == 1.0f)
            *(DWORD*)pf++ = ((DWORD)(int)(pverts[i].fAlpha * 255.0f) << 24) | 0x7fff3f;
        else
            *(DWORD*)pf++ = 0x003f7f00;
    }

    LogoExtrusionMesh.nIds = nedges * 6;
    WORD* pIds = (WORD*)MemAlloc(LogoExtrusionMesh.nIds * sizeof(WORD));
    LogoExtrusionMesh.pIndices = pIds;

    for (e = 0; e < nedges; e++)
    {
        *pIds++ = pedges[e].v0;
        *pIds++ = pedges[e].v1_ext;
        *pIds++ = pedges[e].v0_ext;
        *pIds++ = pedges[e].v1;
        *pIds++ = pedges[e].v1_ext;
        *pIds++ = pedges[e].v0;
    }
}

//
// Scene
//

#ifdef ANI_FULL_INTRO
// Part of the rewritten opening, see bs_intro.cpp. Drawn before the logo, so that the
// glow is always behind it.
void BsWordMark::renderHalos()
{
    CAObject_TextureAlpha::setupRenderer();
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE | D3DTA_ALPHAREPLICATE);
    haloFar.render();
    haloMid.render();
    haloClose.render();
    CAObject_TextureAlpha::restoreRenderer();
}
#endif

void BsWordMark::render()
{
    gpd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, 0xff000000);

    CAObject_Stencil::setupRenderer();
    fullMask.render();
    wireMask.render();
    flatMask.render();
    CAObject_Stencil::restoreRenderer();

    gpd3dDev->SetLight(0, &d3dLight);
    gpd3dDev->SetMaterial(&d3dMaterial);
    gpd3dDev->LightEnable(0, TRUE);
    CAObject_CubeMap_Stencil::setupRenderer();
    fullLogo.render();
    CAObject_CubeMap_Stencil::restoreRenderer();
    gpd3dDev->LightEnable(0, FALSE);

    CAObject_Alpha_Stencil::setupRenderer();
    for (int i = 0; i < 5; i++)
        wireLogo[i].render();
    extrusionLogo.render();
    flatLogo.render();
    CAObject_Alpha_Stencil::restoreRenderer();
}

void BsWordMark::renderAlpha()
{
    int i;

    gpd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);

    CAObject_Glimmer::setupRenderer();
    for (i = 0; i < 6; i++)
        glimmer[i].render();
    CAObject_Glimmer::restoreRenderer();

    CAObject_TextureAlpha::setupRenderer();
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE | D3DTA_ALPHAREPLICATE);
    leftScan.render();
    rightScan.render();

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    logoTM.render();
    tearTM.render();

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE | D3DTA_ALPHAREPLICATE);
    for (i = 0; i < 40; i++)
        sparkList[i].render();
    CAObject_TextureAlpha::restoreRenderer();

    gpd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
}

void BsWordMark::advanceTime(float ftime_elapsed)
{
    int i;

    fullLogo.advanceTime(ftime_elapsed);
    flatLogo.advanceTime(ftime_elapsed);
    extrusionLogo.advanceTime(ftime_elapsed);
    for (i = 0; i < 5; i++)
        wireLogo[i].advanceTime(ftime_elapsed);

    fullMask.advanceTime(ftime_elapsed);
    wireMask.advanceTime(ftime_elapsed);
    flatMask.advanceTime(ftime_elapsed);

    leftScan.advanceTime(ftime_elapsed);
    rightScan.advanceTime(ftime_elapsed);
    haloFar.advanceTime(ftime_elapsed);
    haloClose.advanceTime(ftime_elapsed);
    haloMid.advanceTime(ftime_elapsed);
    logoTM.advanceTime(ftime_elapsed);
    tearTM.advanceTime(ftime_elapsed);

    for (i = 0; i < 40; i++)
        sparkList[i].advanceTime(ftime_elapsed);
    for (i = 0; i < 6; i++)
        glimmer[i].advanceTime(ftime_elapsed);

    fTime = ftime_elapsed;
}

void BsWordMark::init()
{
    D3DVECTOR vel, target_pos;
    D3DMATRIX otw;
    BsQRand rng;
    int j, s;

    //
    // The logo itself
    //
    Set(&vel, 0.0f, 0.0f, 0.0f);
    SetXRotation(Pi * 0.5f, &otw);
    otw._42 = 40.3f;
    Set(&target_pos, 0.0f, 40.3f, 0.0f);

    fullLogo.init(vel, otw, &target_pos, &LogoFullMesh, 4.0f, 10.0f, 4.0f, 4.0f, 4.0f, 5.2f, 1, &CubeTex);
    flatLogo.init(vel, otw, &target_pos, &LogoFlatMesh, 4.0f, 10.0f, 4.0f, 4.0f, 4.0f, 5.2f,
                  1.0f, 4.0f, 10.0f, 0xff6ac029, 2);
    extrusionLogo.init(vel, otw, &target_pos, &LogoExtrusionMesh, 4.0f, 7.25f, 3.5f, 3.5f, 3.5f, 5.2f,
                       1.0f, 4.0f, 6.0f, 0x6fdf3f, 0);
    fullMask.init(vel, otw, &target_pos, &LogoFlatMesh, 4.0f, 10.0f, 3.5f, 3.5f, 3.5f, 5.2f, 1);

    // The wire logo is drawn five times with a tiny offset to thicken the lines.
    float jitters[5][2] = {
        {  0.0f,     0.0f    },
        { -0.0004f, -0.0002f },
        {  0.0004f,  0.0002f },
        { -0.0004f,  0.0002f },
        {  0.0004f, -0.0002f },
    };
    for (j = 0; j < 5; j++)
    {
        D3DMATRIX _otw = otw;

        _otw._41 += jitters[j][0];
        _otw._43 += jitters[j][1];
        wireLogo[j].init(vel, _otw, &target_pos, &LogoWireMesh, 4.0f, 10.0f, 4.0f, 4.0f, 4.0f, 5.2f,
                         (j == 0) ? 0.75f : 0.5f, 4.0f, 10.0f, 0x3faf3f, 3);
    }

    //
    // Stencil wipes: first the wire band, then the flat fill, sweep to the right
    //
    SetIdentity(&otw);
    Set(&vel, 0.15f, 0.0f, 0.0f);
    otw._41 = -0.375f;
    otw._42 = 40.1f;
    otw._43 = 0.035f;
    flatMask.init(vel, otw, NULL, &FlatStencilMesh, 6.8f, 10.0f, 6.8f, 6.8f, 10.0f, 10.0f, 2);

    otw._41 = -0.10875f;
    wireMask.init(vel, otw, NULL, &WireStencilMesh, 6.8f, 10.0f, 6.8f, 6.8f, 10.0f, 10.0f, 3);

    SetZRotation(Pi * 0.5f, &otw);
    otw._41 = -0.125f;
    otw._42 = 40.1f;
    otw._43 = 0.035f;
    leftScan.init(vel, otw, NULL, &ScanMesh, 7.0f, 8.25f, 6.8f, 6.8f, 10.0f, 10.0f,
                  0.65f, 7.1f, 8.0f, 0x00ff00, &CircTex);

    otw._41 = -0.0925f;
    rightScan.init(vel, otw, NULL, &ScanMesh, 6.8f, 8.0f, 6.8f, 6.8f, 10.0f, 10.0f,
                   0.65f, 7.0f, 7.8f, 0x00ff00, &CircTex);

    //
    // Glimmers
    //
    for (j = 0; j < 6; j++)
    {
        float fvis_start, fvis_end, faccel_start, faccel_end, fdeaccel_start, fdeaccel_end;
        float fmax_alpha, ffade_in_end, ffade_out_start;

        SetIdentity(&otw);
        vel.y = 0.0f;

        switch (j)
        {
        case 0:
            vel.x = 0.22f;        vel.z = -0.015f;
            otw._11 = 1.0f;       otw._33 = 0.2f;
            otw._41 = -0.08f;     otw._42 = 40.0f;        otw._43 = 0.055f;
            fvis_start = 5.5f;    fvis_end = 8.0f;
            faccel_start = 5.5f;  faccel_end = 6.6f;
            fdeaccel_start = 10.0f; fdeaccel_end = 10.0f;
            ffade_in_end = 5.9f;  ffade_out_start = 6.5f; fmax_alpha = 0.9f;
            break;
        case 1:
            vel.x = 0.2f;         vel.z = 0.008f;
            otw._11 = 0.3f;       otw._33 = 0.4f;
            otw._41 = -0.08f;     otw._42 = 40.0f;        otw._43 = 0.05f;
            fvis_start = 5.5f;    fvis_end = 8.0f;
            faccel_start = 5.5f;  faccel_end = 5.9f;
            fdeaccel_start = 6.2f; fdeaccel_end = 10.0f;
            ffade_in_end = 5.9f;  ffade_out_start = 6.5f; fmax_alpha = 0.7f;
            break;
        case 2:
            vel.x = 0.15f;        vel.z = -0.01f;
            otw._11 = 0.4f;       otw._33 = 0.5f;
            otw._41 = -0.08f;     otw._42 = 40.0f;        otw._43 = 0.04f;
            fvis_start = 6.0f;    fvis_end = 8.5f;
            faccel_start = 6.0f;  faccel_end = 6.5f;
            fdeaccel_start = 6.8f; fdeaccel_end = 8.0f;
            ffade_in_end = 6.3f;  ffade_out_start = 6.8f; fmax_alpha = 0.9f;
            break;
        case 3:
            vel.x = 0.2f;         vel.z = -0.002f;
            otw._11 = 0.25f;      otw._33 = 0.5f;
            otw._41 = -0.08f;     otw._42 = 40.0f;        otw._43 = 0.02f;
            fvis_start = 6.5f;    fvis_end = 8.7f;
            faccel_start = 6.5f;  faccel_end = 6.5f;
            fdeaccel_start = 6.8f; fdeaccel_end = 7.5f;
            ffade_in_end = 6.6f;  ffade_out_start = 7.3f; fmax_alpha = 1.0f;
            break;
        case 4:
            vel.x = -0.04f;       vel.z = -0.075f;
            otw._11 = 0.2f;       otw._33 = 0.25f;
            otw._41 = 0.01f;      otw._42 = 40.0f;        otw._43 = 0.06f;
            fvis_start = 6.8f;    fvis_end = 9.0f;
            faccel_start = 6.8f;  faccel_end = 7.5f;
            fdeaccel_start = 7.5f; fdeaccel_end = 9.0f;
            ffade_in_end = 6.9f;  ffade_out_start = 7.9f; fmax_alpha = 1.0f;
            break;
        case 5:
            vel.x = 0.16f;        vel.z = 0.0f;
            otw._11 = 0.3f;       otw._33 = 0.75f;
            otw._41 = -0.0925f;   otw._42 = 40.1f;        otw._43 = 0.05f;
            fvis_start = 6.8f;    fvis_end = 8.0f;
            faccel_start = 6.8f;  faccel_end = 6.8f;
            fdeaccel_start = 10.0f; fdeaccel_end = 10.0f;
            ffade_in_end = 7.0f;  ffade_out_start = 7.8f; fmax_alpha = 1.0f;
            break;
        }

        glimmer[j].init(vel, otw, NULL, &GlimmerMesh, fvis_start, fvis_end, faccel_start, faccel_end,
                        fdeaccel_start, fdeaccel_end, fmax_alpha, ffade_in_end, ffade_out_start,
                        0x3fff3f, &CircTex, 1);
    }

    //
    // Halos. These are animated but never drawn in this build.
    //
    SetIdentity(&otw);
    Set(&vel, 0.0f, 0.0f, 0.0f);
    Set(&target_pos, 0.0f, 0.0f, 0.0f);
    otw._42 = 40.1f;

    otw._11 = 7.0f;
    otw._33 = 5.0f;
    haloClose.init(vel, otw, &target_pos, &HaloMesh, 3.5f, 6.4f, 3.5f, 3.5f, 3.5f, 5.3f,
                   0.4f, 5.8f, 5.8f, 0x5fff00, &CircTex);
    otw._11 = 1.75f;
    otw._33 = 1.75f;
    haloMid.init(vel, otw, &target_pos, &HaloMesh, 3.5f, 6.45f, 3.5f, 3.5f, 3.5f, 3.5f,
                 0.3f, 4.0f, 5.8f, 0x5fff00, &CircTex);
    otw._11 = 0.75f;
    otw._33 = 0.75f;
    haloFar.init(vel, otw, &target_pos, &HaloMesh, 3.5f, 6.8f, 3.5f, 3.5f, 3.5f, 5.2f,
                 0.3f, 4.0f, 5.8f, 0x5fff00, &CircTex);

    //
    // Trademarks
    //
    otw._11 = 0.2f;
    otw._33 = 0.2f;
    otw._41 = 0.085f;
    otw._42 = 40.1f;
    otw._43 = 0.2f;
    tearTM.init(vel, otw, NULL, &TradeMarkMesh, 8.2f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f,
                1.0f, 9.3f, 10.0f, 0xffffff, &TradeMarkTex);
    otw._41 = 0.13f;
    otw._43 = 0.048f;
    logoTM.init(vel, otw, NULL, &TradeMarkMesh, 8.2f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f,
                1.0f, 9.3f, 10.0f, 0xffffff, &TradeMarkTex);

    //
    // Sparks that follow the wipe along the top and bottom edge of the logo
    //
    otw._11 = 1.0f;
    otw._33 = 1.0f;
    vel.y = 0.0f;
    rng.SetSeed(0xd00ff00d);
    for (s = 0; s < 40; s++)
    {
        float fpos, fstart_vis, fend_vis, flife;

        vel.x = (float)rng.Rand(100) * 0.0005f;
        vel.z = (float)rng.Rand(100) * 0.0007f + 0.01f;

        fpos = (float)s * (1.0f / 39.0f);
        otw._41 = (float)rng.Rand(100) * 0.00025f + fpos * 0.19f - 0.0925f;
        otw._42 = 40.1f;
        if (rng.Rand(100) > 30)
        {
            otw._43 = 0.051f;
        }
        else
        {
            otw._43 = 0.013f;
            vel.z *= -1.0f;
        }

        fstart_vis = (float)(rng.Rand(100) - 50) * 0.001f + fpos * 1.45f + 6.8f;
        fend_vis   = (float)rng.Rand(150) * 0.02f + fstart_vis + 0.1f;
        flife      = fend_vis - fstart_vis;

        sparkList[s].init(vel, otw, NULL, &SparkMesh, fstart_vis, fend_vis, fstart_vis, fstart_vis,
                          fend_vis - flife * 0.9f, fend_vis - flife * 0.1f,
                          Saturate(Length(vel) * 7.0f + 0.7f), fstart_vis, fend_vis - flife * 0.6f,
                          0x3fff7f, &CircTex);
    }
}

//
// CAObject: constant velocity with acceleration and deacceleration ramps
//

static void MoveTo(float* ppos, float vel, float fdelta, float target)
{
    bool bBefore = *ppos < target;

    *ppos += fdelta * vel;
    // True when the target was crossed, or when the object was at rest on it.
    if (bBefore == (*ppos > target))
        *ppos = target;
}

void BsWordMark::CAObject::advanceTime(float ftime_elapsed)
{
    bVisible = (ftime_elapsed >= fVisStart && ftime_elapsed <= fVisEnd);

    if (ftime_elapsed >= fAccelStart && ftime_elapsed <= fDeaccelEnd)
    {
        float scale, fdelta;

        if (ftime_elapsed <= fAccelEnd)
        {
            scale = (fAccelEnd == fAccelStart) ? 1.0f :
                    Saturate((ftime_elapsed - fAccelStart) / (fAccelEnd - fAccelStart));
        }
        else if (ftime_elapsed >= fDeaccelStart)
        {
            scale = (fDeaccelStart == fDeaccelEnd) ? 0.0f :
                    Saturate(1.0f - (ftime_elapsed - fDeaccelStart) / (fDeaccelEnd - fDeaccelStart));
        }
        else
        {
            scale = 1.0f;
        }

        Set(&vVelCur, scale * vVelMax.x, scale * vVelMax.y, scale * vVelMax.z);

        fdelta = ftime_elapsed - fLastTime;

        if (bUseTargetPos)
        {
            MoveTo(&matOTW._41, vVelCur.x, fdelta, vTargetPos.x);
            MoveTo(&matOTW._42, vVelCur.y, fdelta, vTargetPos.y);
            MoveTo(&matOTW._43, vVelCur.z, fdelta, vTargetPos.z);
        }
        else
        {
            matOTW._41 += fdelta * vVelCur.x;
            matOTW._42 += fdelta * vVelCur.y;
            matOTW._43 += fdelta * vVelCur.z;
        }
    }

    fLastTime = ftime_elapsed;
}

void BsWordMark::CAObject::init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end)
{
    vVelMax       = vel;
    vVelCur       = vel;
    matOTW        = otw;
    fLastTime     = 0.0f;
    pMesh         = pmesh;
    fVisStart     = fvis_start;
    fVisEnd       = fvis_end;
    fAccelStart   = faccel_start;
    fAccelEnd     = faccel_end;
    fDeaccelStart = fdeaccel_start;
    fDeaccelEnd   = fdeaccel_end;

    if (ptarget)
    {
        vTargetPos = *ptarget;
        bUseTargetPos = true;
    }
    else
    {
        bUseTargetPos = false;
    }
}

//
// CAObject_Alpha
//

void BsWordMark::CAObject_Alpha::advanceTime(float ftime_elapsed)
{
    float scale;

    CAObject::advanceTime(ftime_elapsed);

    if (!bVisible)
        return;

    if (ftime_elapsed <= fFadeInEnd)
    {
        scale = (fFadeInEnd == fVisStart) ? 1.0f :
                Saturate((ftime_elapsed - fVisStart) / (fFadeInEnd - fVisStart));
    }
    else if (ftime_elapsed >= fFadeOutStart)
    {
        scale = (fFadeOutStart == fVisEnd) ? 0.0f :
                Saturate(1.0f - (ftime_elapsed - fFadeOutStart) / (fVisEnd - fFadeOutStart));
    }
    else
    {
        scale = 1.0f;
    }

    fAlphaCur = scale * fAlphaMax;
}

void BsWordMark::CAObject_Alpha::init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, FLOAT falpha_max, FLOAT ffade_in_end, FLOAT ffade_out_start, DWORD dwclr)
{
    CAObject::init(vel, otw, ptarget, pmesh, fvis_start, fvis_end, faccel_start, faccel_end, fdeaccel_start, fdeaccel_end);
    fAlphaMax     = falpha_max;
    fAlphaCur     = falpha_max;
    fFadeInEnd    = ffade_in_end;
    fFadeOutStart = ffade_out_start;
    dwClr         = dwclr;
}

//
// CAObject_TextureAlpha: additive, texture * color
//

void BsWordMark::CAObject_TextureAlpha::setupRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    gpd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, FALSE);

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TFACTOR);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
}

void BsWordMark::CAObject_TextureAlpha::restoreRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, TRUE);
}

void BsWordMark::CAObject_TextureAlpha::render()
{
    if (bVisible)
    {
        gpd3dDev->SetTransform(D3DTS_WORLD, &matOTW);
        gpd3dDev->SetTexture(0, pTex);
        gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, ((DWORD)(int)(fAlphaCur * 255.0f) << 24) | dwClr);
        pMesh->render();
    }
}

void BsWordMark::CAObject_TextureAlpha::init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, FLOAT falpha_max, FLOAT ffade_in_end, FLOAT ffade_out_start, DWORD dwclr, LPDIRECT3DTEXTURE8 ptex)
{
    CAObject_Alpha::init(vel, otw, ptarget, pmesh, fvis_start, fvis_end, faccel_start, faccel_end, fdeaccel_start, fdeaccel_end, falpha_max, ffade_in_end, ffade_out_start, dwclr);
    pTex = ptex;
}

//
// CAObject_Stencil: writes the stencil buffer only
//

void BsWordMark::CAObject_Stencil::setupRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
    gpd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, FALSE);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_ALWAYS);
    gpd3dDev->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_REPLACE);

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_DISABLE);
}

// Identical to CAObject_Glimmer::restoreRenderer; the linker folded the two.
void BsWordMark::CAObject_Stencil::restoreRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
}

void BsWordMark::CAObject_Stencil::render()
{
    if (bVisible)
    {
        gpd3dDev->SetRenderState(D3DRS_STENCILREF, nStencilRef);
        gpd3dDev->SetTransform(D3DTS_WORLD, &matOTW);
        pMesh->render();
    }
}

void BsWordMark::CAObject_Stencil::init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, INT stencil_ref)
{
    CAObject::init(vel, otw, ptarget, pmesh, fvis_start, fvis_end, faccel_start, faccel_end, fdeaccel_start, fdeaccel_end);
    nStencilRef = stencil_ref;
}

//
// CAObject_CubeMap_Stencil: lit and reflective, where the stencil matches
//

void BsWordMark::CAObject_CubeMap_Stencil::setupRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_EQUAL);
    gpd3dDev->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_REPLACE);

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR);
    gpd3dDev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
}

void BsWordMark::CAObject_CubeMap_Stencil::restoreRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, FALSE);

    gpd3dDev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    gpd3dDev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
}

void BsWordMark::CAObject_CubeMap_Stencil::render()
{
    if (bVisible)
    {
        D3DMATRIX mat;

        gpd3dDev->SetRenderState(D3DRS_STENCILREF, nStencilRef);
        gpd3dDev->SetTransform(D3DTS_WORLD, &matOTW);

        // Rotate reflection vectors from camera space back to world space.
        mat = gBsApp.logoCamera.matCTW;
        mat._41 = 0.0f;
        mat._42 = 0.0f;
        mat._43 = 0.0f;
        gpd3dDev->SetTransform(D3DTS_TEXTURE0, &mat);
        gpd3dDev->SetTexture(0, pCubeTex);
        pMesh->render();
    }
}

void BsWordMark::CAObject_CubeMap_Stencil::init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, INT stencil_ref, LPDIRECT3DCUBETEXTURE8 pcube_tex)
{
    CAObject_Stencil::init(vel, otw, ptarget, pmesh, fvis_start, fvis_end, faccel_start, faccel_end, fdeaccel_start, fdeaccel_end, stencil_ref);
    pCubeTex = pcube_tex;
}

//
// CAObject_Alpha_Stencil: alpha blended solid color, where the stencil matches
//

void BsWordMark::CAObject_Alpha_Stencil::setupRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    gpd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, FALSE);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_EQUAL);

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
}

void BsWordMark::CAObject_Alpha_Stencil::restoreRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
}

void BsWordMark::CAObject_Alpha_Stencil::render()
{
    if (bVisible)
    {
        gpd3dDev->SetRenderState(D3DRS_STENCILREF, nStencilRef);
        gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, ((DWORD)(int)(fAlphaCur * 255.0f) << 24) | dwClr);
        gpd3dDev->SetTransform(D3DTS_WORLD, &matOTW);
        pMesh->render();
    }
}

void BsWordMark::CAObject_Alpha_Stencil::init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, FLOAT falpha_max, FLOAT ffade_in_end, FLOAT ffade_out_start, DWORD dwclr, INT stencil_ref)
{
    CAObject_Alpha::init(vel, otw, ptarget, pmesh, fvis_start, fvis_end, faccel_start, faccel_end, fdeaccel_start, fdeaccel_end, falpha_max, ffade_in_end, ffade_out_start, dwclr);
    nStencilRef = stencil_ref;
}

//
// CAObject_Glimmer: additive texture, where the stencil matches
//

void BsWordMark::CAObject_Glimmer::setupRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    gpd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, FALSE);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILFUNC, D3DCMP_EQUAL);
    gpd3dDev->SetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TFACTOR);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    gpd3dDev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
}

void BsWordMark::CAObject_Glimmer::restoreRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, TRUE);
    gpd3dDev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
}

void BsWordMark::CAObject_Glimmer::render()
{
    if (bVisible)
    {
        gpd3dDev->SetRenderState(D3DRS_STENCILREF, nStencilRef);
        gpd3dDev->SetTransform(D3DTS_WORLD, &matOTW);
        gpd3dDev->SetTexture(0, pTex);
        gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, ((DWORD)(int)(fAlphaCur * 255.0f) << 24) | dwClr);
        pMesh->render();
    }
}

void BsWordMark::CAObject_Glimmer::init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget_pos, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, FLOAT falpha_max, FLOAT ffade_in_end, FLOAT ffade_out_start, DWORD dwclr, LPDIRECT3DTEXTURE8 ptex, INT stencil_ref)
{
    CAObject_TextureAlpha::init(vel, otw, ptarget_pos, pmesh, fvis_start, fvis_end, faccel_start, faccel_end, fdeaccel_start, fdeaccel_end, falpha_max, ffade_in_end, ffade_out_start, dwclr, ptex);
    nStencilRef = stencil_ref;
}
