/*

File name: bs_tear.h

*/

#ifndef __BS_TEAR_H__
#define __BS_TEAR_H__

#include "bs_mesh.h"

class BsTear {
private:
    BsMesh      TopMeshes[4];
    BsMesh      MidMeshes[4];
    BsMesh      LowMeshes[4];

    D3DVECTOR   vBlendPos[4];

    D3DMATRIX   matBlend[4];

    FLOAT       fAlpha;
    FLOAT       fLightAlpha;

    D3DTexture  Tex;

    FLOAT       fTime;

    void createTopMesh(int id, int nverts_edge, float (*pfn_weight_right)(float, float, float), float (*pfn_weight_left)(float, float, float), const D3DVECTOR& v0, const D3DVECTOR& v1, const D3DVECTOR& v2, bool btex);
    void createMidMesh(int id, int nverts_edge, float (*pfn_weight)(float, float, float), float (*pfn_color)(float, float, float), const D3DVECTOR& v0, const D3DVECTOR& v1, const D3DVECTOR& v2, const D3DVECTOR& v3, const D3DCOLORVALUE& c0, const D3DCOLORVALUE& c1, const D3DCOLORVALUE& c2, const D3DCOLORVALUE& c3);
    void createLowMesh(int id, int nverts_edge, float (*pfn_weight)(float, float, float), float (*pfn_color)(float, float, float), const D3DVECTOR& v0, const D3DVECTOR& v1, const D3DVECTOR& v2, const D3DVECTOR& v3, const D3DCOLORVALUE& c0, const D3DCOLORVALUE& c1, const D3DCOLORVALUE& c2, const D3DCOLORVALUE& c3);

    void init();

    void drawTopLayer();
    void drawMidLayer();
    void drawLowLayer();

public:
    void create();
    void render();
    void advanceTime(float elapsed_time);
};

#endif // __BS_TEAR_H__
