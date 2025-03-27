/*

File name: bs_explosion.h

*/

#ifndef __BS_EXPLOSION_H__
#define __BS_EXPLOSION_H__

#include "bs_prand.h"

typedef struct {
    D3DVECTOR   wpos;
    D3DVECTOR   sNorm;
    D3DVECTOR   angularVel;
    FLOAT       delayTime;
    FLOAT       sDist;
    WORD*       pIndexArray;
    INT         nPrims;
    INT         nTopSurfaceTri;
} frag;

class BsExpl {
private:
    FLOAT                   fStartExplode;
    FLOAT                   fEndVanish;
    INT                     nFragments;
    frag*                   pFrag;
    INT                     nTrianglesInMesh;
    INT                     searchOrder[3];
    INT                     TrianglesInMesh[40];

    void addTriangleToMesh();

    D3DVertexBuffer         VB;
    SHORT*                  pIndices;
    INT                     d3dVertexCount;

    BsQRand                 swap;

    void InitFragVars();

    D3DVECTOR               blurCenter;

    FLOAT                   deviation[10];

public:

    static INT              nHotGlowVerts;

    static D3DLIGHT8        light;
    static D3DMATERIAL8     mat;

    static FLOAT            blurOrientation;
    static FLOAT            blurOrientation2;
    static FLOAT            glowOrientation;

    static D3DTexture       CirTex;

    BOOLEAN         bIsInner;

    void create();
    void render();

};

#endif // __BS_EXPLOSION_H__
