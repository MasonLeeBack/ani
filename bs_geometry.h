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
    const D3DVECTOR& origin,
    D3DVertexBuffer* pvb,
    DWORD fvf,
    FLOAT arc
);

VOID CreateQuad_Fan(
    FLOAT width,
    FLOAT height,
    const D3DVECTOR& origin,
    D3DVertexBuffer* pvb,
    DWORD fvf,
    bool bxy_plane
);

VOID CreateCylinderTube_Strip(
    float fRad,
    float fLen,
    int nRings,
    int nSegs,
    float fArc,
    float fUScalar,
    float fVScalar,
    const D3DVECTOR& origin,
    D3DVertexBuffer* pvb,
    DWORD fvf
);

VOID CreateTorus_Strip(
    float rad_inner,
    float rad_outer,
    int nrings,
    int nsegs,
    const D3DVECTOR& origin,
    D3DVertexBuffer* pvb,
    DWORD fvf
);

#endif // __BS_GEOMETRY_H__
