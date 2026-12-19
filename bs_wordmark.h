/*

File name: bs_wordmark.h

*/

#ifndef __BS_WORDMARK_H__
#define __BS_WORDMARK_H__

#include "bs_mesh.h"

class BsWordMark {
private:
    class CAObject {
    protected:
        BsMesh*     pMesh;

        D3DVECTOR   vVelMax;
        D3DVECTOR   vVelCur;

        D3DMATRIX   matOTW;

        D3DVECTOR   vTargetPos;

        FLOAT       fVisStart;
        FLOAT       fVisEnd;
        FLOAT       fLastTime;
        FLOAT       fAccelStart;
        FLOAT       fAccelEnd;
        FLOAT       fDeaccelStart;
        FLOAT       fDeaccelEnd;

        bool     bVisible;
        bool     bUseTargetPos;
    public:
        void advanceTime(float ftime_elapsed);
        void init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end);
    };

    class CAObject_Alpha : public CAObject {
    protected:
        FLOAT       fAlphaMax;
        FLOAT       fAlphaCur;
        FLOAT       fFadeInEnd;
        FLOAT       fFadeOutStart;

        DWORD       dwClr;
    public:
        void advanceTime(float ftime_elapsed);
        void init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, FLOAT falpha_max, FLOAT ffade_in_end, FLOAT ffade_out_start, DWORD dwclr);
    };

    class CAObject_TextureAlpha : public CAObject_Alpha {
    protected:
        LPDIRECT3DTEXTURE8 pTex;
    public:
        static void setupRenderer();
        static void restoreRenderer();

        void render();
        void init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, FLOAT falpha_max, FLOAT ffade_in_end, FLOAT ffade_out_start, DWORD dwclr, LPDIRECT3DTEXTURE8 ptex);
    };

    class CAObject_Alpha_Stencil : public CAObject_TextureAlpha {
    protected:
        INT         nStencilRef;
    public:
        static void setupRenderer();
        static void restoreRenderer();

        void render();
        void init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, FLOAT falpha_max, FLOAT ffade_in_end, FLOAT ffade_out_start, DWORD dwclr, INT stencil_ref);
    };

    class CAObject_Stencil : public CAObject {
    protected:
        INT         nStencilRef;
    public:
        static void setupRenderer();
        static void restoreRenderer();

        void render();
        void init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, INT stencil_ref);
    };

    class CAObject_CubeMap_Stencil : public CAObject_Stencil {
    protected:
        LPDIRECT3DCUBETEXTURE8 pCubeTex;
    public:
        static void setupRenderer();
        static void restoreRenderer();

        void render();
        void init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, INT stencil_ref, LPDIRECT3DCUBETEXTURE8 pcube_tex);
    };

    class CAObject_Glimmer : public CAObject_TextureAlpha {
    protected:
        INT         nStencilRef;
    public:
        static void setupRenderer();
        static void restoreRenderer();

        void render();
        void init(const D3DVECTOR& vel, const D3DMATRIX& otw, const D3DVECTOR* ptarget, BsMesh* pmesh, FLOAT fvis_start, FLOAT fvis_end, FLOAT faccel_start, FLOAT faccel_end, FLOAT fdeaccel_start, FLOAT fdeaccel_end, FLOAT falpha_max, FLOAT ffade_in_end, FLOAT ffade_out_start, DWORD dwclr, LPDIRECT3DTEXTURE8 ptex, INT stencil_ref);
    };

    CAObject_CubeMap_Stencil fullLogo;
    CAObject_Alpha_Stencil  flatLogo;
    CAObject_Alpha_Stencil  wireLogo[5];
    CAObject_Alpha_Stencil  extrusionLogo;

    CAObject_Stencil        wireMask;
    CAObject_Stencil        flatMask;
    CAObject_Stencil        fullMask;

    CAObject_TextureAlpha   leftScan;
    CAObject_TextureAlpha   rightScan;
    CAObject_TextureAlpha   haloClose;
    CAObject_TextureAlpha   haloMid;
    CAObject_TextureAlpha   haloFar;
    CAObject_TextureAlpha   sparkList[40];
    CAObject_Glimmer        glimmer[6];
    CAObject_TextureAlpha   logoTM;
    CAObject_TextureAlpha   tearTM;

    BsMesh                  SparkMesh;
    BsMesh                  ScanMesh;
    BsMesh                  WireStencilMesh;
    BsMesh                  FlatStencilMesh;
    BsMesh                  HaloMesh;
    BsMesh                  TradeMarkMesh;
    BsMesh                  GlimmerMesh;
    BsMesh                  LogoFullMesh;
    BsMesh                  LogoFlatMesh;
    BsMesh                  LogoWireMesh;
    BsMesh                  LogoExtrusionMesh;

    D3DCubeTexture          CubeTex;

    D3DTexture              CircTex;
    D3DTexture              TradeMarkTex;

    D3DLIGHT8               d3dLight;
    D3DMATERIAL8            d3dMaterial;

    DWORD                   dwAmbient;
    FLOAT                   fTime;

    void uncompress();
    void buildExtrusion();

public:
    void create();
    void init();
    void render();
    void renderAlpha();
#ifdef ANI_FULL_INTRO
    void renderHalos();
#endif
    void advanceTime(float elapsed_time);
};

#endif // __BS_WORDMARK_H__
