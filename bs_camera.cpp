/*

File name: bs_camera.cpp

Reconstructed from XboxKrnl.Exe / XboxKrnl.Pdb (April 25 2001).

*/

#include "precomp.h"
#include "bs_camera.h"

void BsCamera::use()
{
    gpd3dDev->SetTransform(D3DTS_VIEW, &matWTC);
}

void BsCamera::lookAt(const D3DVECTOR& cam_pos, const D3DVECTOR& look_pt, const D3DVECTOR& up)
{
    SetLookAt(cam_pos, look_pt, up, &matWTC);
    SetInverse(matWTC, &matCTW);
}

void BsCamera::translate(const D3DVECTOR& rv)
{
    matCTW._41 += rv.x;
    matCTW._42 += rv.y;
    matCTW._43 += rv.z;
    SetInverse(matCTW, &matWTC);
}

#ifdef ANI_FULL_INTRO
void FlyLogoCamera(BsCamera* pcam, float ftime, float fdelta);      // bs_intro.cpp
#endif

// The logo camera is parked at its final position in this build.
void BsCamera::advanceTime(float felapsed_time, float fdelta)
{
#ifdef ANI_FULL_INTRO
    FlyLogoCamera(this, felapsed_time, fdelta);
#else
    matCTW._42 = 39.79f;
    SetInverse(matCTW, &matWTC);
#endif
}

// The binary damps once per frame, at 60 frames a second.
#ifdef ANI_FULL_INTRO
#define PER_FRAME(k)    powf(k, fdelta * 60.0f)
#else
#define PER_FRAME(k)    (k)
#endif

void BsNebulaCamera::advanceTime(float felapsed_time, float fdelta)
{
    if (felapsed_time <= 1.0f)
    {
        vVel.y = felapsed_time * vVel0.y;
    }
    else if (felapsed_time < 4.0f)
    {
        vVel.y *= PER_FRAME(0.999f);
    }
    else if (felapsed_time >= 4.5f)
    {
        vVel.y *= PER_FRAME(0.98f);
        if (vVel.y < 0.5f)
            vVel.y = 0.5f;
    }

    matCTW._42 += fdelta * vVel.y;
    SetInverse(matCTW, &matWTC);
}

void BsExpCamera::advanceTime(float felapsed_time, float fdelta)
{
    D3DVECTOR v;

    Set(&v, 0.0f, fdelta * vVel0.y, 0.0f);
    translate(v);
}

void BsCamera::init()
{
    D3DVECTOR look, up;

    Set(&vPos0, 0.0f, -45.0f, 0.085f);
    Set(&look, 0.0f, 50.0f, 0.0f);
    Set(&up, 0.0f, 0.0f, 1.0f);
    lookAt(vPos0, look, up);

    Set(&vVel0, 0.0f, 27.6f, 0.0f);
}

void BsNebulaCamera::init()
{
    D3DVECTOR look, up;

    Set(&vPos0, 0.0f, -65.0f, 0.0f);
    Set(&look, 0.0f, 0.0f, 0.0f);
    Set(&up, 0.0f, 0.0f, 1.0f);
    lookAt(vPos0, look, up);

    Set(&vVel0, 0.0f, 22.0f, 0.0f);
}

void BsExpCamera::init()
{
    D3DVECTOR look, up;

    Set(&vPos0, 0.0f, -21.0f, 0.0f);
    Set(&look, 0.0f, 0.0f, 0.0f);
    Set(&up, 0.0f, 0.0f, 1.0f);
    lookAt(vPos0, look, up);

    Set(&vVel0, 0.0f, 5.5f, 0.0f);
}
