/*

File name: bs_intro.cpp

NOT DECOMPILED. The April 25 2001 kernel creates and animates the opening scenes
but does not contain the functions that drew them. This file is a new implementation
of those functions, compiled only when ANI_FULL_INTRO is defined.

Taken from the binary: all meshes, textures, lights, materials, colors, start and
end times, fades, and the camera start positions and speeds.
Made up here: how those are combined on screen, the motion of the fragments, rings
and glows, and the flight of the logo camera.

    0.0 - 3.05 s    the jewel bursts; fragments and rings fly out  (expCamera)
    0.0 -           motes                                          (nebulaCamera)
    2.5 - 9.5  s    through the green tube and the plasma clouds   (nebulaCamera)
    3.5 - 6.8  s    halos, with the logo arriving through them     (logoCamera)
    5.8 -           the tear opens, then the original ending

*/

#include "precomp.h"

#ifdef ANI_FULL_INTRO

#include "bs_app.h"
#include "bs_geometry.h"

extern BsApp gBsApp;

#define EXP_FADE_TIME       0.8f    // fragments fade during their last moments
#define EXP_SPEED           7.0f
#define RING_FADE_IN        0.25f
#define RING_FADE_OUT       2.2f
#define FLASH_START         2.1f    // the core swells and hides the change of scene
#define FLASH_PEAK          2.9f
#define FLASH_END           3.5f
#define CLOUD_LEVEL         0.5f    // many clouds overlap; at full strength they hide the logo

static DWORD AlphaColor(float alpha, DWORD clr)
{
    return ((DWORD)(int)(Saturate(alpha) * 255.0f) << 24) | (clr & 0xffffff);
}

// 0 at a, 1 at b, smooth at both ends
static float SmoothStep(float a, float b, float t)
{
    t = Saturate((t - a) / (b - a));
    return t * t * (3.0f - 2.0f * t);
}

// Rotation by r around a unit axis.
static void SetAxisRotation(const D3DVECTOR& axis, float r, D3DMATRIX* pres)
{
    float c = cosf(r);
    float s = sinf(r);
    float d = 1.0f - c;

    SetIdentity(pres);
    pres->_11 = d * axis.x * axis.x + c;
    pres->_12 = d * axis.x * axis.y + s * axis.z;
    pres->_13 = d * axis.x * axis.z - s * axis.y;
    pres->_21 = d * axis.x * axis.y - s * axis.z;
    pres->_22 = d * axis.y * axis.y + c;
    pres->_23 = d * axis.y * axis.z + s * axis.x;
    pres->_31 = d * axis.x * axis.z + s * axis.y;
    pres->_32 = d * axis.y * axis.z - s * axis.x;
    pres->_33 = d * axis.z * axis.z + c;
}

//
// Additive layers: texture * TFACTOR color, with alpha = TFACTOR alpha * mask alpha.
//

static void BeginAdditive(D3DTexture* pmask)
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    gpd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
    gpd3dDev->SetRenderState(D3DRS_ZENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, FALSE);
    gpd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);

    gpd3dDev->SetTexture(1, pmask);
    gpd3dDev->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 0);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
    gpd3dDev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
    gpd3dDev->SetTextureStageState(1, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
    gpd3dDev->SetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
    gpd3dDev->SetTextureStageState(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
}

static void EndAdditive()
{
    gpd3dDev->SetTexture(1, NULL);
    gpd3dDev->SetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    gpd3dDev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_ZENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, TRUE);
    gpd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
}

//
// Solid lit objects whose alpha comes from TFACTOR.
//

static void BeginSolid(float alpha)
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    gpd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    gpd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    gpd3dDev->SetRenderState(D3DRS_LIGHTING, TRUE);
    gpd3dDev->SetRenderState(D3DRS_SPECULARENABLE, TRUE);
    gpd3dDev->SetRenderState(D3DRS_NORMALIZENORMALS, TRUE);
    gpd3dDev->SetRenderState(D3DRS_AMBIENT, 0xff808080);
    gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, AlphaColor(alpha, 0));

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
}

static void EndSolid()
{
    gpd3dDev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    gpd3dDev->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
    gpd3dDev->SetRenderState(D3DRS_NORMALIZENORMALS, FALSE);
    gpd3dDev->SetRenderState(D3DRS_AMBIENT, 0);
}

//
// Nebula
//

void BsNebula::FadeObject::setupRenderer()
{
    BeginAdditive(gBsApp.nebula.getAlphaMask());
}

void BsNebula::FadeObject::resetRenderer()
{
    EndAdditive();
}

void BsNebula::FadeObject::render()
{
    if (!bVisible)
        return;

    gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, AlphaColor(fAlpha * CLOUD_LEVEL, 0xffffff));
    gpd3dDev->SetTransform(D3DTS_WORLD, &matOTW);
    gpd3dDev->SetTexture(0, pTex);
    pMesh->render();
}

// The tubes fade out towards their ends through the vertex alpha, and are bent by
// blending between two world matrices.
void BsNebula::VertexBlendFO::setupRenderer()
{
    BeginAdditive(NULL);

    gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT2);
    gpd3dDev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    gpd3dDev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    gpd3dDev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_1WEIGHTS);
}

void BsNebula::VertexBlendFO::resetRenderer()
{
    gpd3dDev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
    gpd3dDev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    EndAdditive();
}

void BsNebula::VertexBlendFO::render()
{
    D3DMATRIX scroll;

    if (!bVisible)
        return;

    // A 2D texture transform keeps its translation in the third row.
    SetIdentity(&scroll);
    scroll._31 = gBsApp.fTimeElapsed * -0.06f;
    scroll._32 = gBsApp.fTimeElapsed * 0.04f;

    gpd3dDev->SetTransform(D3DTS_TEXTURE0, &scroll);
    gpd3dDev->SetTransform(D3DTS_WORLD1, &matBlend);
    FadeObject::render();
}

// A small plasma disc in a larger, plain glow. MoteMesh lies in the xy plane, so it is
// turned to face the camera here.
void BsNebula::MoteFO::render()
{
    const D3DMATRIX& cam = gBsApp.nebulaCamera.matCTW;
    D3DTexture* pmask = gBsApp.nebula.getAlphaMask();

    if (!bVisible)
        return;

    for (int pass = 0; pass < 2; pass++)
    {
        float sx = matOTW._11 * (pass ? fScaleX : fGlowScaleX);
        float sy = matOTW._33 * (pass ? fScaleY : fGlowScaleY);
        D3DMATRIX otw = matOTW;

        Set((D3DVECTOR*)&otw._11, cam._11 * sx, cam._12 * sx, cam._13 * sx);
        Set((D3DVECTOR*)&otw._21, cam._21 * sy, cam._22 * sy, cam._23 * sy);
        Set((D3DVECTOR*)&otw._31, cam._31, cam._32, cam._33);

        gpd3dDev->SetTransform(D3DTS_WORLD, &otw);
        gpd3dDev->SetTexture(0, pass ? pTex : pmask);
        gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, pass ? AlphaColor(fAlpha, 0xffffff) : AlphaColor(fGlowAlpha, dwClr));
        pMesh->render();
    }
}

void BsNebula::render()
{
    int i;

    FadeObject::setupRenderer();
    for (i = 0; i < 5; i++)
        bluePlanes[i].render();
    for (i = 0; i < 5; i++)
        greenPlanes[i].render();
    tubePlane.render();
    FadeObject::resetRenderer();

    VertexBlendFO::setupRenderer();
    for (i = 0; i < 4; i++)
        cylinders[i].render();
    VertexBlendFO::resetRenderer();
}

void BsNebula::renderMotes()
{
    FadeObject::setupRenderer();
    for (int i = 0; i < nActiveMotes; i++)
        motes[i].render();
    FadeObject::resetRenderer();
}

//
// Explosion
//

void BsExpl::render()
{
    float ftime = gBsApp.fTimeElapsed;

    if (ftime >= fEndVanish)
        return;

    BeginSolid((fEndVanish - ftime) * (1.0f / EXP_FADE_TIME));
    gpd3dDev->SetLight(0, &light);
    gpd3dDev->SetMaterial(&mat);
    gpd3dDev->LightEnable(0, TRUE);

    gpd3dDev->SetVertexShader(D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE);
    gpd3dDev->SetStreamSource(0, &VB, sizeof(expFVF));

    for (int i = 0; i < nFragments; i++)
    {
        const frag* pf = &pFrag[i];
        float t = max(0.0f, ftime - fStartExplode - pf->delayTime);
        // Fast at first, then drifting. Outer pieces, being lighter, go further.
        float dist = EXP_SPEED * pf->sDist * (1.0f - 1.0f / (1.0f + 1.5f * t)) + t * 0.6f;
        D3DMATRIX otw;

        SetXYZRotation(pf->angularVel.x * t, pf->angularVel.y * t, pf->angularVel.z * t, &otw);
        otw._41 = pf->wpos.x + pf->sNorm.x * dist;
        otw._42 = pf->wpos.y + pf->sNorm.y * dist;
        otw._43 = pf->wpos.z + pf->sNorm.z * dist;

        gpd3dDev->SetTransform(D3DTS_WORLD, &otw);
        D3DDevice_DrawIndexedVertices(D3DPT_TRIANGLELIST, pf->nPrims * 3, (const WORD*)pf->pIndexArray);
    }

    gpd3dDev->LightEnable(0, FALSE);
    EndSolid();
}

//
// Donuts: groups of small rings, each group orbiting its own drifting axis.
//

void BsDonuts::renderAlpha()
{
    float ftime = gBsApp.fTimeElapsed;
    float alpha = Saturate(ftime * (1.0f / RING_FADE_IN)) * (1.0f - SmoothStep(RING_FADE_OUT, RING_FADE_OUT + 0.8f, ftime));
    int i;

    if (alpha <= 0.0f)
        return;

    BeginSolid(alpha);
    gpd3dDev->SetLight(0, &light);
    gpd3dDev->SetMaterial(&mat);
    gpd3dDev->LightEnable(0, TRUE);

    gpd3dDev->SetVertexShader(D3DFVF_XYZ | D3DFVF_NORMAL);
    gpd3dDev->SetStreamSource(0, &TorusVB, Stride_FVF(D3DFVF_XYZ | D3DFVF_NORMAL));

    for (i = 0; i < nRAxis; i++)
    {
        float t = max(0.0f, ftime - rotDelay[i]);

        Set(&rotPos[i], rotStartPos[i].x + rotVelDir[i].x * t * 2.0f,
                        rotStartPos[i].y + rotVelDir[i].y * t * 2.0f,
                        rotStartPos[i].z + rotVelDir[i].z * t * 2.0f);
    }

    for (i = 0; i < nDonuts; i++)
    {
        BsDonut* pd = &donuts[i];
        int axis = pd->axisId % nRAxis;     // create() can pick one past the last axis
        float t = max(0.0f, ftime - rotDelay[axis]);
        // The mesh sits 2 units from its origin, so scaling also widens the orbit.
        float scale = 2.2f * (1.0f - 1.0f / (1.0f + 2.0f * t));
        D3DMATRIX size, spin, orbit, otw;

        SetIdentity(&size);
        size._11 = size._22 = size._33 = scale;
        ConcatMats(size, pd->matRot0, &spin);
        Set(&pd->vPos, pd->vPos0.x * pd->fDist, pd->vPos0.y * pd->fDist, pd->vPos0.z * pd->fDist);
        Set((D3DVECTOR*)&spin._41, pd->vPos.x, pd->vPos.y, pd->vPos.z);
        SetAxisRotation(rotAxis[axis], pd->fAngVel * t * 0.5f, &orbit);
        Set((D3DVECTOR*)&orbit._41, rotPos[axis].x, rotPos[axis].y, rotPos[axis].z);
        ConcatMats(spin, orbit, &otw);

        gpd3dDev->SetTransform(D3DTS_WORLD, &otw);
        D3DDevice_DrawVertices(D3DPT_TRIANGLESTRIP, 0, nTorusVerts);
    }

    gpd3dDev->LightEnable(0, FALSE);
    EndSolid();
}

//
// Jewel: the glassy sphere around the fragments, and the glow of its core.
//

void BsJewel::render()
{
    float ftime = gBsApp.fTimeElapsed;
    float shell = 1.0f - SmoothStep(0.05f, 0.5f, ftime);
    float burst = 1.0f / (1.0f + 6.0f * ftime);
    float swell = SmoothStep(FLASH_START, FLASH_PEAK, ftime);
    float fade  = 1.0f - SmoothStep(FLASH_PEAK, FLASH_END, ftime);
    int i;

    if (fade <= 0.0f)
        return;

    if (shell > 0.0f)
    {
        float scale = 1.0f + ftime * 2.0f;

        for (i = 0; i < 4; i++)
        {
            float a = Pi * 0.5f * (float)i + ftime * 2.0f;

            Set((D3DVECTOR*)&d3dLight[i].Position, cosf(a) * 2.5f, -2.5f, sinf(a) * 2.5f);
            gpd3dDev->SetLight(i, &d3dLight[i]);
            gpd3dDev->LightEnable(i, TRUE);
        }
        gpd3dDev->SetMaterial(&d3dMaterial);

        BeginSolid(shell);
        gpd3dDev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        gpd3dDev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        gpd3dDev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
        gpd3dDev->SetTexture(0, &RadialTex);

        SetIdentity(&jewelOTW);
        jewelOTW._11 = jewelOTW._22 = jewelOTW._33 = scale;
        gpd3dDev->SetTransform(D3DTS_WORLD, &jewelOTW);
        SphereMesh.render();

        gpd3dDev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        EndSolid();
        for (i = 0; i < 4; i++)
            gpd3dDev->LightEnable(i, FALSE);
    }

    // Core, two streaks, and the same radial texture as a wide glow.
    struct { float w, h, angle, alpha; D3DTexture* ptex; DWORD clr; } glow[] = {
        { 2.5f + burst * 5.0f,  2.5f + burst * 5.0f,   BsExpl::glowOrientation,  0.9f,          &RadialTex,       0xffffff },
        { 5.0f + burst * 14.0f, 0.35f + burst * 0.5f,  BsExpl::blurOrientation,  0.6f,          &BsExpl::CirTex,  0xc0ffa0 },
        { 4.0f + burst * 11.0f, 0.3f + burst * 0.4f,   BsExpl::blurOrientation2, 0.5f,          &BsExpl::CirTex,  0xc0ffa0 },
        { 1.0f + burst * 2.0f,  1.0f + burst * 2.0f,   BsExpl::glowOrientation,  1.0f,          &BsExpl::CirTex,  0xffffff },
        { 1.0f + swell * 8.0f,  1.0f + swell * 8.0f,   0.0f,                     swell * 0.7f,  &RadialTex,       0xb0ffb0 },
    };

    BeginAdditive(pAlphaMask);
    for (i = 0; i < sizeof(glow) / sizeof(glow[0]); i++)
    {
        D3DMATRIX size, rot;

        SetIdentity(&size);
        size._11 = glow[i].w;
        size._33 = glow[i].h;
        SetYRotation(glow[i].angle + ftime * 0.15f, &rot);
        ConcatMats(size, rot, &glowOTW);

        gpd3dDev->SetTransform(D3DTS_WORLD, &glowOTW);
        gpd3dDev->SetTexture(0, glow[i].ptex);
        gpd3dDev->SetRenderState(D3DRS_TEXTUREFACTOR, AlphaColor(glow[i].alpha * fade, glow[i].clr));
        GlowMesh.render();
    }
    EndAdditive();
}

//
// The logo camera. The binary only has its start, its speed of 27.6 and the place
// where it stops; here it brakes as it gets there.
//

void FlyLogoCamera(BsCamera* pcam, float ftime, float fdelta)
{
    const float fStop = 39.79f;
    const float fBrake = 3.0f;

    if (ftime > 0.6f)
    {
        float remaining = fStop - pcam->matCTW._42;

        pcam->vVel.y = min(pcam->vVel0.y, remaining * fBrake);
        pcam->matCTW._42 += fdelta * pcam->vVel.y;
    }
    SetInverse(pcam->matCTW, &pcam->matWTC);
}

// Everything behind the logo, drawn right after the screen is cleared.
void BsApp::renderIntro()
{
    nebulaCamera.use();
    nebula.render();
    nebula.renderMotes();

    expCamera.use();
    explosionInner.render();
    explosionOuter.render();
    donuts.renderAlpha();
    jewel.render();
}

#endif // ANI_FULL_INTRO
