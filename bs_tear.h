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

    void createTopMesh();
    void createMidMesh();
    void createLowMesh();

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
