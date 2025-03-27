/*

File name: bs_donuts.h

*/

#ifndef __BS_DONUTS_H__
#define __BS_DONUTS_H__

class BsDonuts {
private:
    D3DVertexBuffer     TorusVB;
    INT                 nTorusVerts;

    struct BsDonut {
        INT         axisId;
        int         lodId;
        float       fAngVel;
        float       fArcRad;
        float       fDist;
        D3DMATRIX   matRot0;
        D3DVECTOR   vPos0;
        D3DVECTOR   vPos;
    };

    BsDonut             donuts[50];

    D3DVECTOR           rotAxis[12];
    D3DVECTOR           rotVelDir[12];
    D3DVECTOR           rotStartPos[12];
    D3DVECTOR           rotPos[12];

    FLOAT               rotDelay[12];

    INT                 nRAxis;
    INT                 nDonuts;

    D3DLIGHT8           light;
    D3DMATERIAL8        mat;

public:
    void create();
    void renderAlpha();
};

#endif // __BS_DONUTS_H__
