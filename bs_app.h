/*

File name: bs_app.h

*/

#ifndef __BS_APP_H__
#define __BS_APP_H__

#include "bs_nebula.h"
#include "bs_jewel.h"
#include "bs_wordmark.h"
#include "bs_donuts.h"
#include "bs_explosion.h"
#include "bs_tear.h"
#include "bs_camera.h"

class BsApp {
public:
    FLOAT           fTimeElapsed;
    BsNebula        nebula;
    BsJewel         jewel;
    BsWordMark      wordMark;
    BsDonuts        donuts;
    BsExpl          explosionInner;
    BsExpl          explosionOuter;
    BsTear          tear;

    void process();

    DWORD           dwLastTick;

    static const FLOAT fRunTime;

    BsCamera        logoCamera;
    BsExpCamera     expCamera;
    BsNebulaCamera  nebulaCamera;

    INT             bootIteration;

    bool init();
    void run();

#ifdef ANI_FULL_INTRO
    void renderIntro();     // bs_intro.cpp
#endif
};

extern "C" void AnipRunAnimation();      // called by animate.c

#endif // __BS_APP_H__
