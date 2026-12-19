/*

File name: bs_explosion.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_app.h"
#include "bs_texgen.h"

extern BsApp gBsApp;

INT          BsExpl::nHotGlowVerts;
D3DLIGHT8    BsExpl::light;
D3DMATERIAL8 BsExpl::mat;
FLOAT        BsExpl::blurOrientation;
FLOAT        BsExpl::blurOrientation2;
FLOAT        BsExpl::glowOrientation;
D3DTexture   BsExpl::CirTex;

int hsv2rgb(int hue, int sat, int value);

// BsExpl::render is not present in this binary.

void ScaleV(D3DVECTOR* pResult, D3DVECTOR* pV, float scalar)
{
    pResult->x = pV->x * scalar;
    pResult->y = pV->y * scalar;
    pResult->z = pV->z * scalar;
}

void SubV(D3DVECTOR* pResult, D3DVECTOR* pV, D3DVECTOR* pMinus)
{
    pResult->x = pV->x - pMinus->x;
    pResult->y = pV->y - pMinus->y;
    pResult->z = pV->z - pMinus->z;
}

// Builds a sphere shell, splits it randomly into fragments of neighbouring
// triangles, and extrudes every fragment between the inner and outer radius.
void BsExpl::create(int tesselation, int averageTrianglesInBlob, float SphereInnerRing, float SphereOuterRing,
                    float explodeStart, float vanishEnd, bool Inner)
{
    int i, d, vi, ti, nTris, nSlices, nVerts, depthColor, surfaceColor;
    int* pnVertSlice;
    D3DVECTOR* oVerts;
    tri* pTriList;

    swap.SetSeed(gBsApp.bootIteration);
    for (i = 0; i < (gBsApp.bootIteration & 15) + 3; i++)
        swap.Rand();

    fStartExplode = explodeStart;
    fEndVanish    = vanishEnd;
    bIsInner      = Inner;

    if (Inner)
    {
        depthColor   = 0xff90ff90;
        surfaceColor = 0xff40e040;
    }
    else
    {
        depthColor   = hsv2rgb(swap.Rand(1535), 32, 224);
        surfaceColor = 0xff101010;
    }

    Set(&blurCenter, 0.0f, 0.0f, 0.0f);

    if (CirTex.Data == 0)
    {
        CreateGlowTexture(64, 64, 0xffa0a070, 1400, 0xbabeface, &CirTex);
        blurOrientation  = (float)swap.Rand(1000) * 0.0031415925f;
        blurOrientation2 = (float)swap.Rand(1000) * 0.0031415925f;
        glowOrientation  = (float)swap.Rand(1000) * 0.0031415925f;
        nHotGlowVerts    = swap.Rand(7) + 5;
    }

    ZeroMemory(&light, sizeof(light));
    light.Type = D3DLIGHT_DIRECTIONAL;
    light.Diffuse.r = 0.8f;  light.Diffuse.g = 1.0f;  light.Diffuse.b = 0.3f;
    light.Specular.r = 0.0f; light.Specular.g = 0.0f; light.Specular.b = 0.0f;
    light.Ambient.r = 0.1f;  light.Ambient.g = 0.1f;  light.Ambient.b = 0.1f;
    Set(&light.Direction, fast_cos(Pi * 0.75f), 1.0f, fast_sin(Pi * 0.75f));

    Set(&mat.Diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    Set(&mat.Ambient, 0.1f, 0.1f, 0.1f, 1.0f);
    Set(&mat.Specular, 1.0f, 1.0f, 1.0f, 1.0f);
    mat.Power = 8.0f;

    //
    // Vertices: slices along x, with more vertices towards the equator.
    //
    if (tesselation > 50)
        tesselation = 50;
    nSlices = (tesselation >> 1) + 2;
    nVerts = 0;
    pnVertSlice = (int*)MemAlloc(nSlices * sizeof(int));
    for (d = 0; d < nSlices; d++)
    {
        pnVertSlice[d] = (int)(fast_sin((float)d / (float)(nSlices - 1) * Pi) * (float)tesselation) + 1;
        nVerts += pnVertSlice[d];
    }

    oVerts = (D3DVECTOR*)MemAlloc(nVerts * sizeof(D3DVECTOR));
    vi = 0;
    nTris = 0;
    for (d = 0; d < nSlices; d++)
    {
        float fSlice = (float)d / (float)(nSlices - 1);
        float x = fast_cos(fSlice * Pi);
        float r = fast_sin(fSlice * Pi);
        float rDelta = (d & 1) ? 0.0f : Pi / (float)pnVertSlice[d];

        if (d >= 1)
        {
            if (pnVertSlice[d] > 1)     nTris += pnVertSlice[d];
            if (pnVertSlice[d - 1] > 1) nTris += pnVertSlice[d - 1];
        }

        for (i = 1; i <= pnVertSlice[d]; i++)
        {
            float theta = (float)i / (float)pnVertSlice[d] * Pi;

            theta = theta + theta + rDelta;
            Set(&oVerts[vi], x, fast_cos(theta) * r, fast_sin(theta) * r);
            Normalize(&oVerts[vi]);
            vi++;
        }
    }

    //
    // Stitch neighbouring slices together, recording triangle adjacency.
    // The original has two copies of the inner loop, one per mostlyBottom case.
    //
    pTriList = (tri*)MemAlloc(nTris * sizeof(tri));
    {
        WORD lastBottomTriangles1[51], lastBottomTriangles2[51];
        WORD* pLastBottomTriangles = lastBottomTriangles1;
        WORD* pNextBottomTriangles = lastBottomTriangles2;
        int starttvi = 0, startbvi = 1;
        bool lastTriangleOnTop = false;

        ti = 0;
        for (d = 1; d < nSlices; d++)
        {
            int nBottom = pnVertSlice[d];
            int nTop    = pnVertSlice[d - 1];
            int btc = (nBottom != 1) ? nBottom : 0;
            int ttc = (nTop != 1) ? nTop : 0;
            int totalTriInStrip = btc + ttc;
            int startOfStripTi = ti, lastTriangle = -1;
            int tvi = 0, bvi = 0;
            bool mostlyBottom = btc > ttc;
            DWORD accum = 0, lastMask = 0, fract;
            WORD* t = pLastBottomTriangles;

            pLastBottomTriangles = pNextBottomTriangles;
            pNextBottomTriangles = t;

            // 16.16 step; a carry into the integer part picks the less common edge.
            fract = 1 - (int)((float)(mostlyBottom ? ttc : btc) / (float)totalTriInStrip * -65536.0f);

            for (int ct = 0; ct < totalTriInStrip; ct++, ti++)
            {
                tri* pt = &pTriList[ti];
                DWORD mask;
                bool bBottomEdge;

                pt->used = 0;
                accum += fract;
                mask = accum & 0xffff0000;
                bBottomEdge = (mask == lastMask) == mostlyBottom;
                lastMask = mask;

                if (bBottomEdge)
                {
                    pt->vi1 = (WORD)(starttvi + tvi);
                    pt->vi2 = (WORD)(startbvi + bvi);
                    pt->vi3 = (WORD)(startbvi + (bvi + 1) % nBottom);
                    pNextBottomTriangles[bvi] = (WORD)ti;
                    bvi = (bvi + 1) % nBottom;
                }
                else
                {
                    pt->vi1 = (WORD)(startbvi + bvi);
                    pt->vi2 = (WORD)(starttvi + (tvi + 1) % nTop);
                    pt->vi3 = (WORD)(starttvi + tvi);
                    pt->neighborf = pLastBottomTriangles[tvi];
                    pTriList[pLastBottomTriangles[tvi]].neighborf = (WORD)ti;
                    tvi = (tvi + 1) % nTop;
                }

                if (lastTriangle > -1)
                {
                    if (bBottomEdge)
                        pt->neighborl = (WORD)lastTriangle;
                    else
                        pt->neighborr = (WORD)lastTriangle;

                    if (lastTriangleOnTop)
                        pTriList[lastTriangle].neighborl = (WORD)ti;
                    else
                        pTriList[lastTriangle].neighborr = (WORD)ti;
                }

                lastTriangleOnTop = !bBottomEdge;
                lastTriangle = ti;
            }

            // Close the ring.
            if (lastTriangleOnTop)
                pTriList[lastTriangle].neighborl = (WORD)startOfStripTi;
            else
                pTriList[lastTriangle].neighborr = (WORD)startOfStripTi;
            if (mostlyBottom)
                pTriList[startOfStripTi].neighborl = (WORD)lastTriangle;
            else
                pTriList[startOfStripTi].neighborr = (WORD)lastTriangle;

            starttvi = startbvi;
            startbvi += nBottom;
        }
    }

    //
    // Group triangles into fragments and extrude them.
    //
    bool proceedLinearly = false;
    int notFoundCnt = 0, linearFindIndex = 0, nTrisSplit = 0, d3di = 0;
    int deviationTIB = averageTrianglesInBlob / 4;
    int stopSearchThresh = nTris / 2;
    expFVF* pDXV = (expFVF*)MemAlloc(nTris * 24 * sizeof(expFVF));
    WORD* indexArray = (WORD*)MemAlloc(nTris * 24 * sizeof(WORD));
    WORD* pIa = indexArray;
    float SphereWeightedAverage;

    searchOrder[0] = 0;
    searchOrder[1] = 1;
    searchOrder[2] = 2;
    pFrag = (frag*)MemAlloc(nTris * sizeof(frag));
    nFragments = swap.Rand(0);      // always 0, but advances the generator
    SphereWeightedAverage = (SphereOuterRing - SphereInnerRing) * 0.5f + SphereInnerRing;

    while (nTrisSplit < nTris)
    {
        D3DVECTOR fragCenter;
        frag* pf;
        int nInBlob, fi, ct, t;

        if (proceedLinearly)
        {
            while (pTriList[linearFindIndex].used)
                linearFindIndex++;
            ti = linearFindIndex;
        }
        else
        {
            int cantfindcount = 0;

            do
            {
                cantfindcount++;
                ti = swap.Rand(nTris);
            } while (pTriList[ti].used && cantfindcount < stopSearchThresh);

            if (cantfindcount >= stopSearchThresh)
            {
                if (++notFoundCnt > 6)
                    proceedLinearly = true;
                for (linearFindIndex = 0; pTriList[linearFindIndex].used; linearFindIndex++)
                    ;
                ti = linearFindIndex;
            }
            else
            {
                notFoundCnt = 0;
            }
        }

        nInBlob = swap.Rand(deviationTIB * 2) + averageTrianglesInBlob - deviationTIB;
        nTrianglesInMesh = 0;
        nFragments++;
        addTriangleToMesh(pTriList, ti, nInBlob - 1);
        nTrisSplit += nTrianglesInMesh;

        fi = nFragments - 1;
        Set(&fragCenter, 0.0f, 0.0f, 0.0f);
        for (ct = 0; ct < nTrianglesInMesh; ct++)
        {
            D3DVECTOR center;

            Set(&center, 0.0f, 0.0f, 0.0f);
            for (t = 0; t < 3; t++)
            {
                D3DVECTOR* pv = &oVerts[pTriList[TrianglesInMesh[ct]].vi[t]];

                center.x += pv->x * SphereWeightedAverage;
                center.y += pv->y * SphereWeightedAverage;
                center.z += pv->z * SphereWeightedAverage;
            }
            fragCenter.x += center.x * (1.0f / 3.0f);
            fragCenter.y += center.y * (1.0f / 3.0f);
            fragCenter.z += center.z * (1.0f / 3.0f);
        }
        ScaleV(&fragCenter, &fragCenter, 1.0f / (float)nTrianglesInMesh);

        pf = &pFrag[fi];
        pf->sDist = Length(fragCenter);
        pf->wpos  = fragCenter;
        pf->sNorm = fragCenter;
        Normalize(&pf->sNorm);
        pf->nTopSurfaceTri = nTrianglesInMesh;
        pf->nPrims = 0;
        pf->pIndexArray = (SHORT*)pIa;

        for (ct = 0; ct < nTrianglesInMesh; ct++)
        {
            tri* pt = &pTriList[TrianglesInMesh[ct]];
            D3DVECTOR tv;
            int edge;

            // Outer face, and the inner face with reversed winding.
            for (t = 0; t < 3; t++)
            {
                D3DVECTOR* pv = &oVerts[pt->vi[t]];
                expFVF* pOut = &pDXV[d3di + t];

                ScaleV(&tv, pv, SphereOuterRing);
                SubV(&pOut[0].pos, &tv, &fragCenter);
                pOut[0].norm = *pv;
                pOut[0].rgba = surfaceColor;
                pIa[t]     = (WORD)(d3di + t);
                pIa[t + 3] = (WORD)(d3di + 5 - t);

                ScaleV(&tv, pv, SphereInnerRing);
                SubV(&pOut[3].pos, &tv, &fragCenter);
                Set(&pOut[3].norm, -pv->x, -pv->y, -pv->z);
                pOut[3].rgba = depthColor;
            }
            d3di += 6;
            pIa += 6;
            pf->nPrims += 2;

            // Walls along the edges that no other triangle of the fragment shares.
            for (edge = 0; edge < 3; edge++)
            {
                WORD lvi = pt->vi[(edge + 2) % 3];
                WORD rvi = pt->vi[edge];
                D3DVECTOR te, n1, n2;
                expFVF* pv = &pDXV[d3di];
                int nc;

                for (nc = 0; nc < nTrianglesInMesh; nc++)
                {
                    tri* po = &pTriList[TrianglesInMesh[nc]];

                    if (nc != ct &&
                        (po->vi1 == lvi || po->vi2 == lvi || po->vi3 == lvi) &&
                        (po->vi1 == rvi || po->vi2 == rvi || po->vi3 == rvi))
                        break;
                }
                if (nc < nTrianglesInMesh)
                    continue;

                ScaleV(&te, &oVerts[lvi], SphereOuterRing);
                SubV(&pv[0].pos, &te, &fragCenter);
                ScaleV(&te, &oVerts[rvi], SphereOuterRing);
                SubV(&pv[1].pos, &te, &fragCenter);
                ScaleV(&te, &oVerts[lvi], SphereInnerRing);
                SubV(&pv[3].pos, &te, &fragCenter);
                ScaleV(&te, &oVerts[rvi], SphereInnerRing);
                SubV(&pv[2].pos, &te, &fragCenter);

                SubV(&n1, &pv[0].pos, &pv[1].pos);
                SubV(&n2, &pv[2].pos, &pv[1].pos);
                Cross(n1, n2, &te);
                Normalize(&te);

                pv[0].norm = pv[1].norm = pv[2].norm = pv[3].norm = te;
                pv[0].rgba = pv[1].rgba = surfaceColor;
                pv[2].rgba = pv[3].rgba = depthColor;

                pIa[0] = (WORD)d3di;
                pIa[1] = (WORD)(d3di + 1);
                pIa[2] = (WORD)(d3di + 2);
                pIa[3] = (WORD)(d3di + 2);
                pIa[4] = (WORD)d3di;
                pIa[5] = (WORD)(d3di + 3);
                pf->nPrims += 2;
                d3di += 4;
                pIa += 6;
            }
        }

        initFragVars(fi);
    }

    d3dVertexCount = d3di;
    BYTE* pBytes = (BYTE*)MemAllocContiguous(d3di * sizeof(expFVF), 4);
    VB.Common = 1;
    VB.Register(pBytes);
    memcpy(pBytes, pDXV, d3dVertexCount * sizeof(expFVF));
    pIndices = indexArray;
}

// Grows a fragment by walking to unused neighbours, newest triangle first,
// with one random swap of the search order per step.
void BsExpl::addTriangleToMesh(tri* pTriList, int triangleIndex, int remaining)
{
    TrianglesInMesh[nTrianglesInMesh++] = triangleIndex;
    pTriList[triangleIndex].used = (short)nFragments;

    while (remaining != 0)
    {
        int a = nTrianglesInMesh - 1;
        int d = swap.Rand(3);
        int e = swap.Rand(3);
        int tmp = searchOrder[d];
        int next = -1;

        searchOrder[d] = searchOrder[e];
        searchOrder[e] = tmp;

        for (; a >= 0 && next == -1; a--)
        {
            tri* pt = &pTriList[TrianglesInMesh[a]];

            for (d = 2; d >= 0; d--)
            {
                if (pTriList[pt->neighbor[searchOrder[d]]].used == 0)
                {
                    next = pt->neighbor[searchOrder[d]];
                    break;
                }
            }
        }
        if (next == -1)
            return;

        remaining--;
        TrianglesInMesh[nTrianglesInMesh++] = next;
        pTriList[next].used = (short)nFragments;
    }
}

void BsExpl::initFragVars(int fragIndex)
{
    frag* pf = &pFrag[fragIndex];

    pf->delayTime = (float)swap.Rand(bIsInner ? 120 : 180) * 0.001f;

    for (int i = 0; i < 3; i++)
        ((float*)&pf->angularVel)[i] = ((float)swap.Rand(4000) - 2000.0f) * 0.001f;
}

void saturate(int* brightest, int* medium, int* darkest, int hue, int sat, int value)
{
    *brightest = value;
    *darkest = (sat * value) >> 8;
    *medium = (((value - *darkest) * (hue & 255)) >> 8) + *darkest;
}

// hue is 0..1535 (six sextants of 256); sat and value are 0..255.
int hsv2rgb(int hue, int sat, int value)
{
    int r = hue, g = 0, b = 0;      // g and b are uninitialised in the original

    switch (hue >> 8)
    {
    case 0: saturate(&r, &g, &b, hue & 255, sat, value);        break;
    case 1: saturate(&g, &r, &b, (-1 - hue) & 255, sat, value); break;
    case 2: saturate(&g, &b, &r, hue, sat, value);              break;
    case 3: saturate(&b, &g, &r, (-1 - hue) & 255, sat, value); break;
    case 4: saturate(&b, &r, &g, hue, sat, value);              // falls through in the binary
    case 5: saturate(&r, &b, &g, (-1 - hue) & 255, sat, value); break;
    }

    return (((r << 8) | g) << 8) | b;
}
