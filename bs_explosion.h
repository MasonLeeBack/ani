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
    SHORT*      pIndexArray;
    INT         nPrims;
    INT         nTopSurfaceTri;
} frag;

typedef struct {
    short       used;           // 0 = free, otherwise number of the owning fragment
    union {
        struct { WORD neighborl, neighborf, neighborr; };
        WORD    neighbor[3];
    };
    union {
        struct { WORD vi1, vi2, vi3; };
        WORD    vi[3];
    };
} tri;

typedef struct {
    D3DVECTOR   pos;
    D3DVECTOR   norm;
    DWORD       rgba;
} expFVF;

class BsExpl {
private:
    FLOAT                   fStartExplode;
    FLOAT                   fEndVanish;
    INT                     nFragments;
    frag*                   pFrag;
    INT                     nTrianglesInMesh;
    INT                     searchOrder[3];
    INT                     TrianglesInMesh[40];

    void addTriangleToMesh(tri* pTriList, int triangleIndex, int remaining);

    D3DVertexBuffer         VB;
    WORD*                   pIndices;
    INT                     d3dVertexCount;

    BsQRand                 swap;

    void initFragVars(int fragIndex);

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

    bool         bIsInner;

    void create(int tesselation, int averageTrianglesInBlob, float SphereInnerRing, float SphereOuterRing, float explodeStart, float vanishEnd, bool Inner);
    void render(); // not present in this binary

};

#endif // __BS_EXPLOSION_H__
