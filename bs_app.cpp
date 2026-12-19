/*

File name: bs_app.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_app.h"

// Simple bump allocators; everything is released at once when the animation ends.
#define ANI_POOL_SIZE        0x300000
#define ANI_CONTIGUOUS_SIZE  0x280000

PBYTE g_pMaxContiguous;
PBYTE g_pNextContiguous;
PBYTE g_pBaseContiguous;
PBYTE g_pMaxAlloc;
PBYTE g_pNextAlloc;
PBYTE g_pBaseAlloc;

LPDIRECT3DDEVICE8 gpd3dDev;
BsApp gBsApp;

const FLOAT BsApp::fRunTime = 10.0f;

extern "C" void AnipRunAnimation()
{
#ifndef ANI_WIN32
    NTSTATUS status;
    HRESULT hr;
    SIZE_T Size = ANI_POOL_SIZE;
    D3DPRESENT_PARAMETERS d3dpp;
#endif
    DWORD Width = 640, Height = 480;
    D3DVIEWPORT8 Viewport;
    D3DMATRIX ProjectionMatrix;

#ifdef ANI_WIN32
    g_pBaseAlloc = (PBYTE)VirtualAlloc(NULL, ANI_POOL_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    g_pNextAlloc = g_pBaseAlloc;
    ASSERT(g_pBaseAlloc);
#else
    g_pBaseAlloc = NULL;
    status = NtAllocateVirtualMemory((PVOID*)&g_pBaseAlloc, 0, &Size, MEM_COMMIT, PAGE_READWRITE);
    g_pNextAlloc = g_pBaseAlloc;
    ASSERT(status == STATUS_SUCCESS);
#endif
    g_pMaxAlloc = g_pNextAlloc + ANI_POOL_SIZE;

#ifdef ANI_WIN32
    g_pBaseContiguous = (PBYTE)VirtualAlloc(NULL, ANI_CONTIGUOUS_SIZE, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#else
    g_pBaseContiguous = (PBYTE)MmAllocateContiguousMemoryEx(ANI_CONTIGUOUS_SIZE, 0, 0x03ffafff, 0,
                                                            PAGE_READWRITE | PAGE_WRITECOMBINE);
#endif
    g_pNextContiguous = g_pBaseContiguous;
    ASSERT(g_pBaseContiguous);
    g_pMaxContiguous = g_pNextContiguous + ANI_CONTIGUOUS_SIZE;

#ifdef ANI_WIN32
    if (!AniWin32CreateDevice(&gpd3dDev, &Width, &Height))
        ASSERT(!"could not create the window or the Direct3D 9 device");
#else
    ZeroMemory(&d3dpp, sizeof(d3dpp));
    d3dpp.BackBufferWidth                 = 640;
    d3dpp.BackBufferHeight                = 480;
    d3dpp.BackBufferFormat                = (D3DFORMAT)7;       // D3DFMT_X8R8G8B8
    d3dpp.BackBufferCount                 = 2;
    d3dpp.MultiSampleType                 = 0x1222;
    d3dpp.SwapEffect                      = (D3DSWAPEFFECT)1;   // D3DSWAPEFFECT_DISCARD
    d3dpp.Windowed                        = FALSE;
    d3dpp.EnableAutoDepthStencil          = TRUE;
    d3dpp.AutoDepthStencilFormat          = (D3DFORMAT)42;      // D3DFMT_D24S8
    d3dpp.Flags                           = 0;
    d3dpp.FullScreen_RefreshRateInHz      = 0;
    d3dpp.FullScreen_PresentationInterval = 1;

    hr = Direct3D_CreateDevice(0, (D3DDEVTYPE)1, NULL, 0, &d3dpp, &gpd3dDev);
    ASSERT(SUCCEEDED(hr));
#endif

    for (int i = 0; i < 4; i++)
    {
        gpd3dDev->SetTextureStageState(i, D3DTSS_MINFILTER, 3);
        gpd3dDev->SetTextureStageState(i, D3DTSS_MAGFILTER, 3);
        gpd3dDev->SetTextureStageState(i, D3DTSS_MIPFILTER, 2);
        gpd3dDev->SetTextureStageState(i, D3DTSS_MAXANISOTROPY, 3);
    }

    Viewport.X      = 0;
    Viewport.Y      = 0;
    Viewport.Width  = Width;
    Viewport.Height = Height;
    Viewport.MinZ   = 0.0f;
    Viewport.MaxZ   = 1.0f;
    gpd3dDev->SetViewport(&Viewport);

    SetProjection(Pi * (1.0f / 3.0f), 0.75f, 0.1f, 200.0f, &ProjectionMatrix);
    gpd3dDev->SetTransform(D3DTS_PROJECTION, &ProjectionMatrix);

    gBsApp.init();
    gBsApp.dwLastTick = NtGetTickCount();
    gBsApp.run();

    gpd3dDev->Release();

#ifdef ANI_WIN32
    VirtualFree(g_pBaseContiguous, 0, MEM_RELEASE);
    VirtualFree(g_pBaseAlloc, 0, MEM_RELEASE);
#else
    MmFreeContiguousMemory(g_pBaseContiguous);
    NtFreeVirtualMemory((PVOID*)&g_pBaseAlloc, &Size, MEM_RELEASE);
#endif
}

void* MemAlloc(size_t Size)
{
    PBYTE pb = g_pNextAlloc;

    g_pNextAlloc += (Size + 15) & ~15;
    ASSERT(g_pNextAlloc < g_pMaxAlloc);
    return pb;
}

void* MemAllocContiguous(size_t Size, DWORD Alignment)
{
    PBYTE pb = (PBYTE)(((ULONG_PTR)g_pNextContiguous + Alignment - 1) & ~((ULONG_PTR)Alignment - 1));

    g_pNextContiguous = pb + Size;
    ASSERT(g_pNextContiguous < g_pMaxContiguous);
    return pb;
}

bool BsApp::init()
{
    fTimeElapsed = 0.0f;

    nebula.create();
    jewel.create();
    explosionInner.create(bootIteration / 10 + 30, 16 - bootIteration % 16, 0.25f, 0.6f, 0.1f, 3.0f, true);
    explosionOuter.create(26, 16, 0.6f, 0.8f, 0.0f, 3.05f, false);
    donuts.create();
    tear.create();
    wordMark.create();
    logoCamera.init();
    expCamera.init();
    nebulaCamera.init();

    return true;
}

void BsApp::run()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
    gpd3dDev->SetRenderState(D3DRS_ALPHAREF, 1);

#ifdef ANI_FULL_INTRO
    fTimeElapsed = 0.0f;
#else
    // This build starts at the logo. The earlier scenes are still created, but the
    // code that drew them is not in the binary; see bs_intro.cpp for a substitute.
    fTimeElapsed = 6.2f;
#endif

#ifdef ANI_WIN32
    // Holds the final picture until the window is closed.
    while (!g_fAniQuit)
        process();
#else
    while (fTimeElapsed <= fRunTime)
        process();
#endif
}

void BsApp::process()
{
    DWORD time = NtGetTickCount();
    float fDelta = (float)min(time - dwLastTick, 33) * 0.001f;

    fTimeElapsed += fDelta;
#ifdef ANI_WIN32
    // At exactly fRunTime the logo is already switched off, so stop just before.
    if (fTimeElapsed > fRunTime - 0.01f)
        fTimeElapsed = fRunTime - 0.01f;
#endif

    logoCamera.advanceTime(fTimeElapsed, fDelta);
    expCamera.advanceTime(fTimeElapsed, fDelta);
    nebulaCamera.advanceTime(fTimeElapsed, fDelta);

#ifdef ANI_FULL_INTRO
    tear.advanceTime(fTimeElapsed);
#else
    tear.advanceTime(10.0f);    // always fully open
#endif
    nebula.advanceTime(fTimeElapsed);
    wordMark.advanceTime(fTimeElapsed);

    gpd3dDev->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1.0f, 0);

#ifdef ANI_FULL_INTRO
    renderIntro();
#endif

    logoCamera.use();
#ifdef ANI_FULL_INTRO
    wordMark.renderHalos();
#endif
    wordMark.render();
    wordMark.renderAlpha();
    tear.render();

    gpd3dDev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);

    gpd3dDev->Present(NULL, NULL, NULL, NULL);
    gpd3dDev->BlockUntilIdle();

    dwLastTick = time;
}

#ifndef ANI_WIN32
extern "C" void __cdecl XDebugError(char* Module, char* Format, ...)
{
    __asm int 3
}
#endif
