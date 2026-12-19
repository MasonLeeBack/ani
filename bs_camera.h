/*

File name: bs_camera.h

*/

#ifndef __BS_CAMERA_H__
#define __BS_CAMERA_H__

class BsCamera {
public:
    D3DVECTOR vPos0;
    D3DVECTOR vVel0;
    D3DVECTOR vVel;

    D3DMATRIX matCTW;
    D3DMATRIX matWTC;

    void init();
    void advanceTime(float elapsed_time, float delta);

    void use();

    void lookAt(const D3DVECTOR& cam_pos, const D3DVECTOR& look_pt, const D3DVECTOR& up);
    void translate(const D3DVECTOR& rv);
};

class BsNebulaCamera : public BsCamera {
public:
    void init();
    void advanceTime(float elapsed_time, float delta);
};

class BsExpCamera : public BsCamera {
public:
    void init();
    void advanceTime(float elapsed_time, float delta);
};

#endif // __BS_CAMERA_H__
