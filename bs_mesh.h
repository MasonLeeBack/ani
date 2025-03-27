/*

File name: bs_mesh.h

*/

#ifndef __BS_MESH_H__
#define __BS_MESH_H__

class BsMesh {
public:
    D3DVertexBuffer         VB;    // this[0];

    DWORD                   dwFVF;   // this[3];
    D3DPRIMITIVETYPE        primType;   // this[4];
    INT                     nVts;     // this[5];
    UINT                    nStride;          // this[6];
    WORD*                   pIndices;       // this[7];
    INT                     nIds;      // this[8];

    void render(); 
};

#endif // __BS_MESH_H__
