/*

File name: ani_win32.cpp

Windows host for the animation: window, Direct3D 9 device, and the Xbox D3D8
calls on top of it. NOT part of the original library.

  ani.exe                   play; the last frame stays up until Esc or close
  ani.exe /capture <dir>    render at a fixed 60 steps/s in a hidden window and
                            write every 15th frame to <dir> as a .bmp

*/

#include "precomp.h"
#include "bs_swizzle.h"
#include "bs_app.h"

#include <shellapi.h>
#include <stdio.h>
#include <string.h>
#include <unordered_map>

#define ANI_WIDTH               960     // any 4:3 size
#define ANI_HEIGHT              720
#define ANI_CAPTURE_INTERVAL    15
#ifdef ANI_FULL_INTRO
#define ANI_CAPTURE_FRAMES      615     // 0 to 10 s, and a little more
#else
#define ANI_CAPTURE_FRAMES      240     // 6.2 s to the end at 10 s, and a little more
#endif

BOOL g_fAniQuit;

static HWND                 s_hwnd;
static IDirect3D9*          s_pd3d;
static IDirect3DDevice9*    s_pdev;
static D3DDevice            s_device;

static const void*          s_pVertices;
static UINT                 s_nStride;

static WCHAR                s_szCapture[MAX_PATH];
static DWORD                s_nFrame;

// Direct3D 9 copies of the textures, keyed by the memory the pixels live in.
static std::unordered_map<ULONG_PTR, IDirect3DBaseTexture9*> s_textures;

static void Fail(const char* sz)
{
    fprintf(stderr, "ani: %s\n", sz);
    if (!s_szCapture[0])
        MessageBoxA(s_hwnd, sz, "ani", MB_OK | MB_ICONERROR);
    ExitProcess(1);
}

void AniWin32AssertFailed(const char* expr, const char* file, int line)
{
    char sz[1024];

    _snprintf_s(sz, _TRUNCATE, "Assertion failed: %s\n%s:%d", expr, file, line);
    Fail(sz);
}

static void Check(HRESULT hr, const char* what)
{
    if (FAILED(hr))
    {
        char sz[256];

        _snprintf_s(sz, _TRUNCATE, "%s failed (0x%08lx)", what, (DWORD)hr);
        Fail(sz);
    }
}

DWORD NtGetTickCount()
{
    LARGE_INTEGER now, freq;

    if (s_szCapture[0])
        return s_nFrame * 1000 / 60;

    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&freq);
    return (DWORD)(now.QuadPart / freq.QuadPart * 1000 + now.QuadPart % freq.QuadPart * 1000 / freq.QuadPart);
}

//
// Textures
//

void XGSwizzleRect(const void* psrc, DWORD pitch, const RECT* prect, void* pdst,
                   DWORD width, DWORD height, const POINT* ppoint, DWORD bytes_per_pixel)
{
    Swizzler swiz;

    ASSERT(!prect && !ppoint);
    if (!pitch)
        pitch = width * bytes_per_pixel;

    swiz.Init(width, height, 1);
    for (DWORD y = 0; y < height; y++)
    {
        for (DWORD x = 0; x < width; x++)
        {
            memcpy((BYTE*)pdst + (swiz.m_u | swiz.m_v) * bytes_per_pixel,
                   (const BYTE*)psrc + y * pitch + x * bytes_per_pixel, bytes_per_pixel);
            swiz.m_u = (swiz.m_u - swiz.m_MaskU) & swiz.m_MaskU;
        }
        swiz.m_v = (swiz.m_v - swiz.m_MaskV) & swiz.m_MaskV;
    }
}

static void Unswizzle(const BYTE* psrc, BOOL alpha_only, DWORD width, DWORD height, const D3DLOCKED_RECT* plr)
{
    Swizzler swiz;

    swiz.Init(width, height, 1);
    for (DWORD y = 0; y < height; y++)
    {
        DWORD* pdst = (DWORD*)((BYTE*)plr->pBits + y * plr->Pitch);

        for (DWORD x = 0; x < width; x++)
        {
            DWORD i = swiz.m_u | swiz.m_v;

            // The Xbox reads A8 textures as white + alpha; on the PC they are black.
            pdst[x] = alpha_only ? ((DWORD)psrc[i] << 24) | 0xffffff : ((const DWORD*)psrc)[i];
            swiz.m_u = (swiz.m_u - swiz.m_MaskU) & swiz.m_MaskU;
        }
        swiz.m_v = (swiz.m_v - swiz.m_MaskV) & swiz.m_MaskV;
    }
}

static IDirect3DBaseTexture9* GetTexture(const D3DBaseTexture* ptex)
{
    // Format: bit 2 cube map, bits 8-15 pixel format, 20-23 and 24-27 log2 of the size
    DWORD format = (ptex->Format >> 8) & 0xff;
    DWORD width  = 1 << ((ptex->Format >> 20) & 15);
    DWORD height = 1 << ((ptex->Format >> 24) & 15);
    BOOL  alpha_only = (format == 0x19);        // D3DFMT_A8, otherwise D3DFMT_A8R8G8B8
    const BYTE* pbits = (const BYTE*)ptex->Data;
    IDirect3DBaseTexture9*& pentry = s_textures[ptex->Data];
    D3DLOCKED_RECT lr;

    if (pentry)
        return pentry;

    ASSERT(format == 0x06 || format == 0x19);

    if (ptex->Format & 4)
    {
        IDirect3DCubeTexture9* pcube;

        Check(s_pdev->CreateCubeTexture(width, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &pcube, NULL), "CreateCubeTexture");
        for (int face = 0; face < 6; face++)
        {
            Check(pcube->LockRect((D3DCUBEMAP_FACES)face, 0, &lr, NULL, 0), "LockRect");
            Unswizzle(pbits + face * width * height * 4, alpha_only, width, height, &lr);
            pcube->UnlockRect((D3DCUBEMAP_FACES)face, 0);
        }
        pentry = pcube;
    }
    else
    {
        IDirect3DTexture9* p2d;

        Check(s_pdev->CreateTexture(width, height, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &p2d, NULL), "CreateTexture");
        Check(p2d->LockRect(0, &lr, NULL, 0), "LockRect");
        Unswizzle(pbits, alpha_only, width, height, &lr);
        p2d->UnlockRect(0);
        pentry = p2d;
    }

    return pentry;
}

//
// Device
//

void D3DDevice::SetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
    s_pdev->SetRenderState(state, value);
}

void D3DDevice::SetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE type, DWORD value)
{
    if (type >= D3DTSS_SAMPLER_BASE)
        s_pdev->SetSamplerState(stage, (D3DSAMPLERSTATETYPE)(type - D3DTSS_SAMPLER_BASE), value);
    else
        s_pdev->SetTextureStageState(stage, type, value);
}

void D3DDevice::SetTransform(D3DTRANSFORMSTATETYPE state, const D3DMATRIX* pmat)
{
    s_pdev->SetTransform(state, pmat);
}

void D3DDevice::SetTexture(DWORD stage, D3DBaseTexture* ptex)
{
    s_pdev->SetTexture(stage, ptex ? GetTexture(ptex) : NULL);
}

void D3DDevice::SetLight(DWORD index, const D3DLIGHT8* plight)      { s_pdev->SetLight(index, plight); }
void D3DDevice::SetMaterial(const D3DMATERIAL8* pmat)               { s_pdev->SetMaterial(pmat); }
void D3DDevice::LightEnable(DWORD index, BOOL enable)               { s_pdev->LightEnable(index, enable); }
void D3DDevice::SetVertexShader(DWORD fvf)                          { s_pdev->SetFVF(fvf); }
void D3DDevice::SetViewport(const D3DVIEWPORT8* pviewport)          { s_pdev->SetViewport(pviewport); }

void D3DDevice::SetStreamSource(UINT stream, D3DVertexBuffer* pvb, UINT stride)
{
    ASSERT(stream == 0);
    s_pVertices = (const void*)pvb->Data;
    s_nStride = stride;
}

void D3DDevice::Clear(DWORD count, const D3DRECT* prects, DWORD flags, DWORD color, float z, DWORD stencil)
{
    s_pdev->Clear(count, prects, flags, color, z, stencil);
    s_pdev->BeginScene();       // the Xbox has no scenes
}

static UINT PrimCount(D3DPRIMITIVETYPE type, UINT nverts)
{
    switch (type)
    {
    case D3DPT_LINELIST:        return nverts / 2;
    case D3DPT_TRIANGLELIST:    return nverts / 3;
    case D3DPT_TRIANGLESTRIP:
    case D3DPT_TRIANGLEFAN:     return nverts < 3 ? 0 : nverts - 2;
    default:                    ASSERT(!"unexpected primitive type"); return 0;
    }
}

void D3DDevice_DrawVertices(D3DPRIMITIVETYPE type, UINT start, UINT nverts)
{
    Check(s_pdev->DrawPrimitiveUP(type, PrimCount(type, nverts), (const BYTE*)s_pVertices + start * s_nStride, s_nStride),
          "DrawPrimitiveUP");
}

void D3DDevice_DrawIndexedVertices(D3DPRIMITIVETYPE type, UINT nverts, const WORD* pindices)
{
    static std::vector<WORD> rebased;
    UINT min_index = 0xffff, max_index = 0;

    if (!nverts)
        return;
    for (UINT i = 0; i < nverts; i++)
    {
        min_index = min(min_index, pindices[i]);
        max_index = max(max_index, pindices[i]);
    }

    // D3D copies every vertex it is given, so give it only the range this call uses.
    rebased.resize(nverts);
    for (UINT i = 0; i < nverts; i++)
        rebased[i] = (WORD)(pindices[i] - min_index);

    Check(s_pdev->DrawIndexedPrimitiveUP(type, 0, max_index - min_index + 1, PrimCount(type, nverts), rebased.data(),
                                         D3DFMT_INDEX16, (const BYTE*)s_pVertices + min_index * s_nStride, s_nStride),
          "DrawIndexedPrimitiveUP");
}

static void CaptureFrame()
{
    IDirect3DSurface9 *pback, *presolve, *psys;
    D3DSURFACE_DESC desc;
    D3DLOCKED_RECT lr;
    BITMAPFILEHEADER bfh = { 0 };
    BITMAPINFOHEADER bih = { sizeof(bih) };
    WCHAR sz[MAX_PATH + 32];
    FILE* pf;

    Check(s_pdev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &pback), "GetBackBuffer");
    pback->GetDesc(&desc);
    Check(s_pdev->CreateRenderTarget(desc.Width, desc.Height, desc.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &presolve, NULL), "CreateRenderTarget");
    Check(s_pdev->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &psys, NULL), "CreateOffscreenPlainSurface");
    Check(s_pdev->StretchRect(pback, NULL, presolve, NULL, D3DTEXF_NONE), "StretchRect");
    Check(s_pdev->GetRenderTargetData(presolve, psys), "GetRenderTargetData");
    Check(psys->LockRect(&lr, NULL, D3DLOCK_READONLY), "LockRect");

    bih.biWidth     = desc.Width;
    bih.biHeight    = -(LONG)desc.Height;
    bih.biPlanes    = 1;
    bih.biBitCount  = 32;
    bfh.bfType      = 'MB';
    bfh.bfOffBits   = sizeof(bfh) + sizeof(bih);
    bfh.bfSize      = bfh.bfOffBits + desc.Width * desc.Height * 4;

    _snwprintf_s(sz, _TRUNCATE, L"%s\\frame%04lu.bmp", s_szCapture, s_nFrame);
    if (_wfopen_s(&pf, sz, L"wb"))
        Fail("cannot write to the capture directory");
    fwrite(&bfh, sizeof(bfh), 1, pf);
    fwrite(&bih, sizeof(bih), 1, pf);
    for (UINT y = 0; y < desc.Height; y++)
        fwrite((BYTE*)lr.pBits + y * lr.Pitch, 4, desc.Width, pf);
    fclose(pf);

    psys->UnlockRect();
    psys->Release();
    presolve->Release();
    pback->Release();
}

void D3DDevice::Present(const RECT*, const RECT*, void*, void*)
{
    MSG msg;
    HRESULT hr;

    s_pdev->EndScene();

    if (s_szCapture[0] && s_nFrame % ANI_CAPTURE_INTERVAL == 0)
        CaptureFrame();
    s_nFrame++;
    if (s_szCapture[0] && s_nFrame > ANI_CAPTURE_FRAMES)
        g_fAniQuit = TRUE;

    hr = s_pdev->Present(NULL, NULL, NULL, NULL);
    if (hr == D3DERR_DEVICELOST)
        Sleep(50);              // handled below
    else
        Check(hr, "Present");

    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
            g_fAniQuit = TRUE;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // Nothing here recreates a lost device; Windows 10 and 11 only lose a windowed
    // one when the display driver is reset.
    if (s_pdev->TestCooperativeLevel() == D3DERR_DEVICENOTRESET)
        Fail("the display device was reset");
}

ULONG D3DDevice::Release()
{
    for (auto& entry : s_textures)
        entry.second->Release();
    s_textures.clear();
    s_pdev->Release();
    s_pd3d->Release();
    if (IsWindow(s_hwnd))
        DestroyWindow(s_hwnd);
    return 0;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE)
            PostQuitMessage(0);
        return 0;
    case WM_CLOSE:
        PostQuitMessage(0);     // the window goes away in Release
        return 0;
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

BOOL AniWin32CreateDevice(LPDIRECT3DDEVICE8* ppdev, DWORD* pwidth, DWORD* pheight)
{
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    WNDCLASSW wc = { 0 };
    RECT rc = { 0, 0, ANI_WIDTH, ANI_HEIGHT };
    D3DPRESENT_PARAMETERS d3dpp = { 0 };

    SetProcessDPIAware();

    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = GetModuleHandleW(NULL);
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = L"ani";
    RegisterClassW(&wc);

    AdjustWindowRect(&rc, style, FALSE);
    s_hwnd = CreateWindowW(L"ani", L"Xbox boot animation", style, CW_USEDEFAULT, CW_USEDEFAULT,
                           rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, wc.hInstance, NULL);
    if (!s_hwnd)
        return FALSE;

    s_pd3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!s_pd3d)
        return FALSE;

    d3dpp.BackBufferWidth        = ANI_WIDTH;
    d3dpp.BackBufferHeight       = ANI_HEIGHT;
    d3dpp.BackBufferFormat       = D3DFMT_X8R8G8B8;
    d3dpp.BackBufferCount        = 1;
    d3dpp.SwapEffect             = D3DSWAPEFFECT_DISCARD;
    d3dpp.hDeviceWindow          = s_hwnd;
    d3dpp.Windowed               = TRUE;
    d3dpp.EnableAutoDepthStencil = TRUE;
    d3dpp.AutoDepthStencilFormat = D3DFMT_D24S8;
    d3dpp.PresentationInterval   = s_szCapture[0] ? D3DPRESENT_INTERVAL_IMMEDIATE : D3DPRESENT_INTERVAL_ONE;

    // The Xbox build asks for antialiasing as well.
    if (SUCCEEDED(s_pd3d->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_X8R8G8B8, TRUE, D3DMULTISAMPLE_4_SAMPLES, NULL)) &&
        SUCCEEDED(s_pd3d->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, D3DFMT_D24S8, TRUE, D3DMULTISAMPLE_4_SAMPLES, NULL)))
        d3dpp.MultiSampleType = D3DMULTISAMPLE_4_SAMPLES;

    // Software vertex processing guarantees vertex blending, which the tear needs.
    if (FAILED(s_pd3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, s_hwnd,
                                    D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &d3dpp, &s_pdev)))
        return FALSE;

    if (!s_szCapture[0])
        ShowWindow(s_hwnd, SW_SHOWDEFAULT);

    *ppdev = &s_device;
    *pwidth = ANI_WIDTH;
    *pheight = ANI_HEIGHT;
    return TRUE;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    int argc;
    WCHAR** argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    if (argc == 3 && !_wcsicmp(argv[1], L"/capture"))
        wcscpy_s(s_szCapture, argv[2]);

    AnipRunAnimation();
    return 0;
}
