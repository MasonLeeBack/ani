/*

File name: bs_donuts.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_app.h"
#include "bs_geometry.h"
#include "bs_prand.h"

extern BsApp gBsApp;

// BsDonuts::renderAlpha is not present in this binary.

void BsDonuts::create()
{
    BsQRand rng;
    D3DVECTOR origin;
    int i;

    Set(&origin, 0.0f, 2.0f, 0.0f);

    nTorusVerts = 224;
    CreateTorus_Strip(0.0424995f, 0.0499500036f, 15, 6, origin, &TorusVB, D3DFVF_XYZ | D3DFVF_NORMAL);

    rng.Init(gBsApp.bootIteration + 0xbeefface);

    // min() evaluates Rand() twice, exactly as the binary does.
    nDonuts = min(rng.Rand(15) + gBsApp.bootIteration % 20 + 15, 50);
    nRAxis  = min(rng.Rand(6) + nDonuts / 6 - 1, 12);

    light.Type = D3DLIGHT_DIRECTIONAL;
    Set(&light.Diffuse, 0.9f, 0.9f, 0.9f, 1.0f);
    Set(&light.Specular, 0.7f, 0.7f, 0.7f, 1.0f);
    Set(&light.Ambient, 0.2f, 0.2f, 0.2f, 1.0f);
    Set(&light.Direction, 0.0f, 1.0f, -1.0f);

    Set(&mat.Diffuse, 0.35f, 0.65f, 0.25f, 1.0f);
    Set(&mat.Ambient, 0.25f, 0.45f, 0.25f, 1.0f);
    Set(&mat.Specular, 1.0f, 1.0f, 1.0f, 1.0f);
    mat.Power = 20.0f;

    for (i = 0; i < nRAxis * 3; i++)
    {
        ((float*)rotAxis)[i]     = (float)rng.Rand(100) - 50.0f;
        ((float*)rotStartPos)[i] = (float)(rng.Rand(1500) - 750) * 0.001f;
    }

    for (i = 0; i < nRAxis; i++)
    {
        rotVelDir[i].x = (float)rng.Rand(100) - 50.0f;
        rotVelDir[i].y = (float)rng.Rand(1000) + 1000.0f;
        rotVelDir[i].z = (float)rng.Rand(100) - 50.0f;
        rotDelay[i]    = (float)rng.Rand(200) * 0.001f;

        Normalize(&rotAxis[i]);
        Normalize(&rotVelDir[i]);
        rotVelDir[i].y *= 0.7f;
    }

    for (i = 0; i < nDonuts; i++)
    {
        BsDonut* pd = &donuts[i];
        D3DVECTOR eul, p;
        float d;

        pd->fAngVel = (float)rng.Rand(25) * 0.01f + Pi * 1.5f;
        pd->vPos0.x = (float)rng.Rand(100) - 50.0f;
        pd->vPos0.y = (float)rng.Rand(100) - 50.0f;
        pd->vPos0.z = (float)rng.Rand(100) - 50.0f;
        pd->fDist   = 0.5f;
        Normalize(&pd->vPos0);

        pd->axisId = rng.Rand(nRAxis + 1);

        d = Dot(pd->vPos0, rotAxis[pd->axisId]);
        Set(&p, d * rotAxis[pd->axisId].x, d * rotAxis[pd->axisId].y, d * rotAxis[pd->axisId].z);
        pd->fArcRad = Length(p);

        eul.x = (float)rng.Rand(360);
        eul.y = (float)rng.Rand(360);
        eul.z = (float)rng.Rand(360);
        Scale(&eul, DegreeToRad);
        SetXYZRotation(eul.x, eul.y, eul.z, &pd->matRot0);
    }
}
