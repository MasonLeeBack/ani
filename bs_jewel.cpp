/*

File name: bs_jewel.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_app.h"
#include "bs_geometry.h"
#include "bs_texgen.h"
#include "bs_swizzle.h"
#include "radial_array.h"

extern BsApp gBsApp;

// BsJewel::render is not present in this binary.

void BsJewel::create()
{
    D3DVECTOR origin;

    createRadialTexture();

    // The original refers to BsNebula::AlphaMask here (gBsApp + 0x171c).
    pAlphaMask = gBsApp.nebula.getAlphaMask();

    Set(&origin, 0.0f, 0.0f, 0.0f);

    SphereMesh.dwFVF    = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1;
    SphereMesh.nStride  = Stride_FVF(SphereMesh.dwFVF);
    SphereMesh.nVts     = 3060;
    SphereMesh.primType = D3DPT_TRIANGLESTRIP;
    CreateSphere_Strip(0.82f, 30, 50, origin, &SphereMesh.VB, SphereMesh.dwFVF, Pi);

    GlowMesh.dwFVF    = D3DFVF_XYZ | D3DFVF_TEX1;
    GlowMesh.nStride  = Stride_FVF(GlowMesh.dwFVF);
    GlowMesh.nVts     = 4;
    GlowMesh.primType = D3DPT_TRIANGLEFAN;
    CreateQuad_Fan(1.0f, 1.0f, origin, &GlowMesh.VB, GlowMesh.dwFVF, false);

    d3dLight[0].Type = D3DLIGHT_POINT;
    Set(&d3dLight[0].Diffuse, 0.5f, 0.5f, 0.5f, 1.0f);
    Set(&d3dLight[0].Specular, 1.0f, 1.0f, 0.5f, 1.0f);
    Set(&d3dLight[0].Ambient, 0.2f, 0.2f, 0.2f, 1.0f);
    d3dLight[0].Attenuation0 = 0.0f;
    d3dLight[0].Attenuation1 = 0.1f;
    d3dLight[0].Attenuation2 = 0.0f;
    d3dLight[0].Range = 30.0f;

    d3dLight[1] = d3dLight[0];
    d3dLight[2] = d3dLight[0];
    d3dLight[3] = d3dLight[0];

    Set(&d3dMaterial.Diffuse, 0.5f, 0.5f, 0.5f, 1.0f);
    Set(&d3dMaterial.Ambient, 0.4f, 0.4f, 0.4f, 1.0f);
    Set(&d3dMaterial.Specular, 1.0f, 1.0f, 1.0f, 1.0f);
    d3dMaterial.Power = 8.0f;

    SetIdentity(&jewelOTW);
    SetIdentity(&glowOTW);
}

void BsJewel::createRadialTexture()
{
    Swizzler swiz;
    BsQRand noise;
    DWORD* pBits;
    int x, y;

    RadialTex.Common = 0x00840001;
    RadialTex.Format = 0x0771062a;      // 128x128 swizzled A8R8G8B8
    pBits = (DWORD*)MemAllocContiguous(0x10000, 128);
    RadialTex.Register(pBits);
    pBits = (DWORD*)WRITE_COMBINED(pBits);

    noise.Init();
    swiz.Init(128, 128, 1);

    for (y = 0; y < 128; y++)
    {
        float ySquare = ((float)y * (1.0f / 128.0f) - 0.5f) * ((float)y * (1.0f / 128.0f) - 0.5f);

        for (x = 0; x < 128; x++)
        {
            float fx = (float)x * (1.0f / 128.0f) - 0.5f;
            float dist = fast_sqrt(fx * fx + ySquare);
            int ci = (int)(dist * 536.39996f + 0.5f);
            DWORD dwNoise = noise.Rand() & 0x00070f00;
            DWORD alpha, clr;

            dist += dist;
            if (dist >= 1.0f)
                dist = 1.0f;
            alpha = (DWORD)(int)(fast_sin(dist * Pi * 0.05f) * 255.0f) << 24;

            if ((DWORD)ci >= 298)
                ci = 0;

            clr = ((DWORD)radialArray[ci] - 0x10000) << 8;

            // Saturate green when adding the noise carries out of it.
            if (((clr & 0xffff) + (dwNoise & 0xffff)) & 0x10000)
                clr = (clr + dwNoise) | 0xff00;
            else
                clr = clr + dwNoise;

            pBits[swiz.Get2D()] = clr | alpha;
            swiz.IncU();
        }
        swiz.IncV();
    }
}
