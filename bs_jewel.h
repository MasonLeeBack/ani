/*

File name: bs_jewel.h

*/

#ifndef __BS_JEWEL_H__
#define __BS_JEWEL_H__

#include "bs_mesh.h"

class BsJewel {
private:
    D3DTexture      RadialTex;
    D3DTexture*     pAlphaMask;

    BsMesh          GlowMesh;
    BsMesh          SphereMesh;

    void createRadialTexture();
public:
    D3DMATRIX       glowOTW;
    D3DMATRIX       jewelOTW;

    D3DLIGHT8       d3dLight[4];
    D3DMATERIAL8    d3dMaterial;

    void create();
    void render();
};

#endif // __BS_JEWEL_H__
