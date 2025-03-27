/*

File name: bs_geometry.h

*/

#ifndef __BS_GEOMETRY_H__
#define __BS_GEOMETRY_H__

UINT Stride_FVF(DWORD fvf);

VOID CreateSphere_Strip(
    FLOAT rad,
    INT nrings,
    INT nsegs,
    D3DVECTOR origin,
    LPDIRECT3DVERTEXBUFFER8 pvb,
    DWORD fvf,
    FLOAT arc
);

VOID CreateQuad_Fan(
    FLOAT width,
    FLOAT height,
    D3DVECTOR* origin,
    LPDIRECT3DVERTEXBUFFER8 pvb,
    DWORD fvf,
    BOOLEAN bxy_plane,
    LPD3DVECTOR* pv
);

VOID CreateCylinderTube_Strip(
    float fRad,
    float fLen,
    int nRings,
    int nSegs,
    float fArc,
    float fUScalar,
    float fVScalar,
    D3DVECTOR* origin,
    D3DVertexBuffer* pvb,
    DWORD fvf
);

#endif // __BS_GEOMETRY_H__
