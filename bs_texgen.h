/*

File name: bs_texgen.h

*/

#ifndef __BS_TEXGEN_H__
#define __BS_TEXGEN_H__

#ifndef STARTUPANIMATION
#define ALLOC_TEX_MEM(nb) MemAlloc(nb)
#define FREE_TEX_MEM(pb)  MemFree(pb) 
#else
#define ALLOC_TEX_MEM(nb) MemAllocContiguous(nb,D3DTEXTURE_ALIGNMENT)
#define FREE_TEX_MEM(pb)  MemFreeContiguous(pb)
#endif


inline DWORD GetMaxMipCountFromSize(DWORD size )
{
	DWORD c = 0;
	
	while(size >>= 1) 
		++c;
	
	return c;
}

void CreateAlphaCircleTexture(int noise, int seed, LPDIRECT3DTEXTURE8 pTexture);
void CreateGlowTexture(int width,int height,int colorScale,int noise,int seed, LPDIRECT3DTEXTURE8 pTexture);

unsigned long* CreatePlasmaData(int nSize, int nNoise, int nRngSeed, int nClrMask, int nClrSeed, bool bUseClrSeed, unsigned int intensityMax, int negativeProb);
void CreatePlasmaTexture(int nSize, int nNoise, int nRngSeed, int nClrMask, int nClrSeed, bool bUseClrSeed, unsigned int intensityMax, int negativeProb, LPDIRECT3DTEXTURE8 pTexture);

#endif // __BS_TEXGEN_H__
