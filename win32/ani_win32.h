/*

File name: ani_win32.h

Windows (x86 and x86_64) stand-in for the XDK and kernel headers. NOT part of the
original library. The Xbox D3D8 interfaces the animation uses are mapped onto
Direct3D 9, whose fixed function pipeline has the same states under the same names.

*/

#ifndef __ANI_WIN32_H__
#define __ANI_WIN32_H__

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>

//
// Kernel
//

void AniWin32AssertFailed(const char* expr, const char* file, int line);
#define ASSERT(e) ((e) ? (void)0 : AniWin32AssertFailed(#e, __FILE__, __LINE__))

DWORD NtGetTickCount();     // milliseconds, like the kernel's

//
// Resources. On the Xbox these are plain structures that point at memory owned by
// the application. Data is pointer sized here, so class layouts differ from the PDB.
//

struct D3DResource
{
    DWORD     Common;
    ULONG_PTR Data;
    DWORD     Lock;

    void Register(void* pv) { Data = (ULONG_PTR)pv; }
};

struct D3DBaseTexture : D3DResource
{
    DWORD Format;           // NV2A format word, decoded in ani_win32.cpp
    DWORD Size;
};

struct D3DTexture      : D3DBaseTexture {};
struct D3DCubeTexture  : D3DBaseTexture {};
struct D3DVertexBuffer : D3DResource {};

typedef D3DTexture*      LPDIRECT3DTEXTURE8;
typedef D3DCubeTexture*  LPDIRECT3DCUBETEXTURE8;
typedef D3DLIGHT9        D3DLIGHT8;
typedef D3DMATERIAL9     D3DMATERIAL8;
typedef D3DVIEWPORT9     D3DVIEWPORT8;

// Texture stage states that became sampler states in Direct3D 9. The values are
// out of range for a real stage state, which is how SetTextureStageState tells.
#define D3DTSS_SAMPLER_BASE     0x1000
#define D3DTSS_MAGFILTER        ((D3DTEXTURESTAGESTATETYPE)(D3DTSS_SAMPLER_BASE + D3DSAMP_MAGFILTER))
#define D3DTSS_MINFILTER        ((D3DTEXTURESTAGESTATETYPE)(D3DTSS_SAMPLER_BASE + D3DSAMP_MINFILTER))
#define D3DTSS_MIPFILTER        ((D3DTEXTURESTAGESTATETYPE)(D3DTSS_SAMPLER_BASE + D3DSAMP_MIPFILTER))
#define D3DTSS_MAXANISOTROPY    ((D3DTEXTURESTAGESTATETYPE)(D3DTSS_SAMPLER_BASE + D3DSAMP_MAXANISOTROPY))

struct D3DDevice
{
    void  SetRenderState(D3DRENDERSTATETYPE state, DWORD value);
    void  SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value);
    void  SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX* pmat);
    void  SetTexture(DWORD stage, D3DBaseTexture* ptex);
    void  SetLight(DWORD index, const D3DLIGHT8* plight);
    void  SetMaterial(const D3DMATERIAL8* pmat);
    void  LightEnable(DWORD index, BOOL enable);
    void  SetVertexShader(DWORD fvf);
    void  SetStreamSource(UINT stream, D3DVertexBuffer* pvb, UINT stride);
    void  SetViewport(const D3DVIEWPORT8* pviewport);
    void  Clear(DWORD count, const D3DRECT* prects, DWORD flags, DWORD color, float z, DWORD stencil);
    void  Present(const RECT*, const RECT*, void*, void*);
    void  BlockUntilIdle() {}
    ULONG Release();
};

typedef D3DDevice* LPDIRECT3DDEVICE8;

void D3DDevice_DrawVertices(D3DPRIMITIVETYPE type, UINT start, UINT nverts);
void D3DDevice_DrawIndexedVertices(D3DPRIMITIVETYPE type, UINT nverts, const WORD* pindices);

void XGSwizzleRect(const void* psrc, DWORD pitch, const RECT* prect, void* pdst,
                   DWORD width, DWORD height, const POINT* ppoint, DWORD bytes_per_pixel);

//
// Window and device
//

extern BOOL g_fAniQuit;             // set once the window has been closed

BOOL AniWin32CreateDevice(LPDIRECT3DDEVICE8* ppdev, DWORD* pwidth, DWORD* pheight);

#endif // __ANI_WIN32_H__
