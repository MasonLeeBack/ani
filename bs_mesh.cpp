/*

File name: bs_mesh.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_mesh.h"

void BsMesh::render()
{
    gpd3dDev->SetVertexShader(dwFVF);
    gpd3dDev->SetStreamSource(0, &VB, nStride);

    if (pIndices)
    {
        D3DDevice_DrawIndexedVertices(primType, nIds, pIndices);
    }
    else
    {
        D3DDevice_DrawVertices(primType, 0, nVts);
    }
}
