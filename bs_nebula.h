/*

File name: bs_nebula.h

*/

#ifndef __BS_NEBULA_H__
#define __BS_NEBULA_H__

#include "bs_mesh.h"

class BsNebula {
private:
    class FadeObject {
    public:
        BsMesh*             pMesh;

        LPDIRECT3DTEXTURE8  pTex;

        D3DMATRIX           matOTW;

        FLOAT               fStart;
        FLOAT               fEnd;
        FLOAT               fMaxAlpha;
        FLOAT               fFadeInEnd;
        FLOAT               fFadeOutStart;
        bool             bVisible;
        FLOAT               fAlpha;

        static void setupRenderer();
        static void resetRenderer();

        void render(); // Sadly omitted :(
        void init(float fstart, float fend, float ffade_in_end, float ffade_out_start, float fmax_alpha, BsMesh* pmesh, LPDIRECT3DTEXTURE8 ptex, const D3DMATRIX& otw);
        void advanceTime(float ftime);
    };

    class VertexBlendFO : public FadeObject {
    public:
        D3DMATRIX           matBlend;

        static void setupRenderer();
        static void resetRenderer();

        void render();
        void init(float fstart, float fend, float ffade_in_end, float ffade_out_start, float fmax_alpha, BsMesh* pmesh, LPDIRECT3DTEXTURE8 ptex, const D3DMATRIX& otw, const D3DMATRIX& blend);
    };

    class MoteFO : public FadeObject {
    public:
        DWORD               dwClr;

        FLOAT               fScaleX;
        FLOAT               fScaleY;
        FLOAT               fGlowScaleX;
        FLOAT               fGlowScaleY;
        FLOAT               fMaxGlowAlpha;
        FLOAT               fGlowAlpha;

        void render();
        void init(float fstart, float fend, float ffade_in_end, float ffade_out_start, float fmax_alpha, BsMesh* pmesh, LPDIRECT3DTEXTURE8 ptex, const D3DMATRIX& otw, float fscalex, float fscaley, float fglow_scalex, float fglow_scaley, float fmax_glow_alpha, DWORD dwclr);
        void advanceTime(float ftime);
    };

    MoteFO          motes[30];
    VertexBlendFO   cylinders[4];
    FadeObject      greenPlanes[5];
    FadeObject      bluePlanes[5];

    FadeObject      tubePlane;
    BsMesh          CylinderMesh;
    BsMesh          PlaneMesh;
    BsMesh          MoteMesh;

    FLOAT           fTime;

    INT             nActiveMotes;

    D3DTexture      GreenPlasmaTex[5];
    D3DTexture      BluePlasmaTex[5];
    D3DTexture      AlphaMask;
public:

    void create();
    void init();
    void advanceTime(float elapsed_time);
    void render();
    void renderMotes();

    // Not in the original; AlphaMask was reachable some other way.
    D3DTexture* getAlphaMask() { return &AlphaMask; }
};

#endif // __BS_NEBULA_H__
