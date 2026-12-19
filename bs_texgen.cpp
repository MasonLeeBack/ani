/*

File name: bs_texgen.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_prand.h"
#include "bs_swizzle.h"
#include "bs_texgen.h"

DWORD* CreatePlasmaData(int nSize, int nNoise, int nRngSeed, int nClrMask, int nClrSeed,
                        bool bUseClrSeed, unsigned int intensityMax, int negativeProb)
{
    DWORD* pBase = (DWORD*)MemAlloc(nSize * nSize * 4);
    DWORD* pPixel = pBase;
    DWORD* pTooFar = pBase + nSize * nSize;
    BsQRand rng;
    bool bSquare, bSecondPass;
    int curX, curY, curStep, curSize, curNoise;

    ZeroMemory(pBase, nSize * nSize * 4);
    rng.SetSeed(nRngSeed);

    if (bUseClrSeed)
    {
        pBase[0] = nClrSeed;
    }
    else
    {
        DWORD dwR = rng.Rand(intensityMax) & 0xff;
        DWORD dwG = rng.Rand(intensityMax) & 0xff;
        DWORD dwB = rng.Rand(intensityMax) & 0xff;

        pBase[0] = (((dwR << 8) | dwG) << 8) | dwB;
    }

    bSecondPass = false;
    curNoise = nNoise >> 1;
    curSize = curX = curY = nSize >> 1;
    curStep = nSize;
    bSquare = true;

    // Diamond-square subdivision that wraps at the edges.
    while (curSize > 0)
    {
        int lx = curX - curSize;
        int rx = curX + curSize;
        int ly = curY - curSize;
        int uy = curY + curSize;
        DWORD crn0, crn1, crn2, crn3, dwR, dwG, dwB;

        if (lx < 0)      lx += nSize;
        if (rx >= nSize) rx -= nSize;
        if (ly < 0)      ly += nSize;
        if (uy >= nSize) uy -= nSize;

        if (bSquare)
        {
            crn0 = pBase[uy * nSize + rx];      // NE, NW, SE, SW
            crn1 = pBase[uy * nSize + lx];
            crn2 = pBase[ly * nSize + rx];
            crn3 = pBase[ly * nSize + lx];
        }
        else
        {
            crn0 = pBase[curY * nSize + rx];    // E, W, S, N
            crn1 = pBase[curY * nSize + lx];
            crn2 = pBase[ly * nSize + curX];
            crn3 = pBase[uy * nSize + curX];
        }

        dwR = ((crn0 >> 16) + (crn1 >> 16) + (crn2 >> 16) + (crn3 >> 16)) >> 2;
        dwG = (((crn0 >> 8) & 0xff) + ((crn1 >> 8) & 0xff) + ((crn2 >> 8) & 0xff) + ((crn3 >> 8) & 0xff)) >> 2;
        dwB = ((crn0 & 0xff) + (crn1 & 0xff) + (crn2 & 0xff) + (crn3 & 0xff)) >> 2;

        if (rng.Rand(100) > negativeProb)
        {
            dwR += rng.Rand(curNoise);
            dwG += rng.Rand(curNoise);
            dwB += rng.Rand(curNoise);
            if (dwR > intensityMax) dwR = intensityMax;
            if (dwG > intensityMax) dwG = intensityMax;
            if (dwB > intensityMax) dwB = intensityMax;
        }
        else
        {
            dwR -= rng.Rand(curNoise);
            dwG -= rng.Rand(curNoise);
            dwB -= rng.Rand(curNoise);
            if (dwR > 255) dwR = 0;     // wrapped below zero
            if (dwG > 255) dwG = 0;
            if (dwB > 255) dwB = 0;
        }

        pBase[curY * nSize + curX] = ((((dwR << 8) | dwG) << 8) | dwB) & nClrMask;

        curX += curStep;
        if (curX < nSize)
            continue;

        curY += curStep;
        if (bSquare)
        {
            curX = curSize;
            if (curY >= nSize)
            {
                curY = 0;
                bSquare = false;
            }
        }
        else if (curY < nSize)
        {
            curX = bSecondPass ? 0 : curSize;
        }
        else if (bSecondPass)
        {
            curStep = curSize;
            curNoise >>= 1;
            curSize >>= 1;
            curX = curY = curSize;
            bSquare = true;
            bSecondPass = false;
        }
        else
        {
            curX = 0;
            curY = curSize;
            bSecondPass = true;
        }
    }

    // Alpha is the brightest of the three channels.
    for (; pPixel != pTooFar; pPixel++)
    {
        DWORD b = *pPixel & 0xff;
        DWORD g = (*pPixel >> 8) & 0xff;
        DWORD r = (*pPixel >> 16) & 0xff;

        *pPixel |= max(r, max(g, b)) << 24;
    }

    return pBase;
}

#ifdef ANI_WIN32

// C versions of the two assembly loops below, bit for bit.

static DWORD GlowIntensity(int x, int y, int cntrx, int cntry, int scale, int noise, int* pseed)
{
    DWORD dx = (DWORD)(x - cntrx) << scale;
    DWORD dy = (DWORD)(y - cntry) << scale;
    DWORD dist2 = dx * dx + dy * dy;
    DWORD level = (dist2 <= 0x1000000) ? 0x1000000 - dist2 : 0;
    DWORD amp = (DWORD)(((ULONGLONG)level * (DWORD)noise) >> 32);
    DWORD carry = (amp != 0);           // left in CF by mul, consumed by rcl
    DWORD s = (DWORD)*pseed;

    s = ((s << 13) | (carry << 12) | (s >> 20)) - (s - 11);
    *pseed = (int)s;

    level -= (DWORD)(((ULONGLONG)amp * s) >> 32) << 15;
    if ((int)level < 0)
        level = 0;

    return (level >> 16) & 0xff;
}

static DWORD GlowPixel(DWORD level, DWORD colorScale, DWORD seed)
{
    DWORD clr;

    clr  =  (level * (colorScale & 0xff)) >> 8;
    clr |=  (level * ((colorScale >> 8) & 0xff)) & 0xff00;
    clr |= ((level * ((colorScale >> 16) & 0xff)) & 0xff00) << 8;
    clr |= ((level * (colorScale >> 24)) & 0xff00) << 16;

    return clr ^ (seed & 0x03030303);
}

#endif // ANI_WIN32

void CreateGlowTexture(int width, int height, int colorScale, int noise, int seed, LPDIRECT3DTEXTURE8 pTexture)
{
    Swizzler swiz;
    DWORD* pBits;
    int scale, cntrx, cntry, x, y, n;

    pTexture->Common = 0x00840001;
    if (width == 64)
    {
        ASSERT(height == 64);
        pTexture->Format = 0x0661062a;
    }
    else
    {
        ASSERT(width == 128 && height == 128);
        pTexture->Format = 0x0771062a;
    }

    pBits = (DWORD*)MemAllocContiguous(width * height * 4, 128);
    pTexture->Register(pBits);
    pBits = (DWORD*)WRITE_COMBINED(pBits);

    scale = 1;
    for (n = 0x1000 / width; n != 1; n >>= 1)
        scale++;

    cntrx = (width - 1) / 2;
    cntry = (height - 1) / 2;
    swiz.Init(width, height, 1);

    for (y = 0; y < height; y++)
    {
        for (x = 0; x < width; x++)
        {
            DWORD* pPixel = &pBits[swiz.Get2D()];

            // Note: rcl pulls in the carry left behind by "mul noise".
#ifdef ANI_WIN32
            *pPixel = GlowPixel(GlowIntensity(x, y, cntrx, cntry, scale, noise, &seed), colorScale, seed);
#else
            __asm
            {
                mov ecx, scale
                mov eax, x
                mov ebx, y
                sub eax, cntrx
                sub ebx, cntry
                shl eax, cl
                imul eax
                shl ebx, cl
                xchg ebx, eax
                mov edi, pPixel
                imul eax
                mov edx, 4096*4096
                add ebx, eax
                sub edx, ebx
                jae noOverflow1
                xor edx, edx
            noOverflow1:
                mov ebx, edx
                mov eax, ebx
                mul noise
                mov ecx, seed
                mov eax, edx
                mov edx, ecx
                rcl ecx, 13
                sub edx, 11
                sub ecx, edx
                mov seed, ecx
                mul ecx
                shl edx, 15
                sub ebx, edx
                jge bxOk1
                xor ebx, ebx
            bxOk1:
                and ebx, 0xff0000
                shr ebx, 16
                mov eax, ebx
                mul BYTE PTR colorScale
                mov ecx, eax
                mov eax, ebx
                shr ecx, 8
                mul BYTE PTR colorScale + 1
                mov edx, eax
                and edx, 0xff00
                mov eax, ebx
                or ecx, edx
                mul BYTE PTR colorScale + 2
                mov edx, eax
                and edx, 0xff00
                mov eax, ebx
                shl edx, 8
                or ecx, edx
                mul BYTE PTR colorScale + 3
                mov edx, seed
                and eax, 0xff00
                shl eax, 16
                and edx, 0x3030303
                or ecx, eax
                xor ecx, edx
                mov [edi], ecx
            }
#endif

            swiz.IncU();
        }
        swiz.IncV();
    }
}

// 128x128, 8 bits per pixel.
void CreateAlphaCircleTexture(int noise, int seed, LPDIRECT3DTEXTURE8 pTexture)
{
    Swizzler swiz;
    BYTE* pBits;
    int scale, cntrx, cntry, x, y, n;

    pTexture->Common = 0x00840001;
    pTexture->Format = 0x0771192a;
    pBits = (BYTE*)MemAllocContiguous(0x4000, 128);
    pTexture->Register(pBits);
    pBits = (BYTE*)WRITE_COMBINED(pBits);

    scale = 1;
    for (n = 32; n != 1; n >>= 1)
        scale++;

    cntrx = cntry = 63;
    swiz.Init(128, 128, 1);

    for (y = 0; y < 128; y++)
    {
        for (x = 0; x < 128; x++)
        {
            BYTE* pPixel = &pBits[swiz.Get2D()];

#ifdef ANI_WIN32
            *pPixel = (BYTE)GlowIntensity(x, y, cntrx, cntry, scale, noise, &seed);
#else
            __asm
            {
                mov ecx, scale
                mov eax, x
                mov ebx, y
                sub eax, cntrx
                sub ebx, cntry
                shl eax, cl
                imul eax
                shl ebx, cl
                xchg ebx, eax
                mov edi, pPixel
                imul eax
                mov edx, 4096*4096
                add ebx, eax
                sub edx, ebx
                jae noOverflow1
                xor edx, edx
            noOverflow1:
                mov ebx, edx
                mov eax, ebx
                mul noise
                mov ecx, seed
                mov eax, edx
                mov edx, ecx
                rcl ecx, 13
                sub edx, 11
                sub ecx, edx
                mov seed, ecx
                mul ecx
                shl edx, 15
                sub ebx, edx
                jge bxOk1
                xor ebx, ebx
            bxOk1:
                and ebx, 0xff0000
                shr ebx, 16
                mov [edi], bl
            }
#endif

            swiz.IncU();
        }
        swiz.IncV();
    }
}

void CreatePlasmaTexture(int nSize, int nNoise, int nRngSeed, int nClrMask, int nClrSeed,
                         bool bUseClrSeed, unsigned int intensityMax, int negativeProb,
                         LPDIRECT3DTEXTURE8 pTexture)
{
    DWORD* pBits;
    DWORD* pData;

    pTexture->Common = 0x00840001;
    if (nSize == 128)
    {
        pTexture->Format = 0x0771062a;
    }
    else
    {
        ASSERT(nSize == 256);
        pTexture->Format = 0x0881062a;
    }

    pBits = (DWORD*)MemAllocContiguous(nSize * nSize * 4, 128);
    pTexture->Register(pBits);
    pBits = (DWORD*)WRITE_COMBINED(pBits);

    pData = CreatePlasmaData(nSize, nNoise, nRngSeed, nClrMask, nClrSeed, bUseClrSeed, intensityMax, negativeProb);
    XGSwizzleRect(pData, 0, NULL, pBits, nSize, nSize, NULL, 4);
}
