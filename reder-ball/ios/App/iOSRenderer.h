#pragma once
// REDER BALL — محرّك رسوم iOS (OpenGL ES 2.0) بالـ C++، نفس مشهد النسخة الأندرويدية
#include <cstddef>

class iOSRenderer {
public:
    bool init();                 // يُستدعى بعد جهوزة السياق (على GL thread)
    void resize(int w, int h);
    void draw(const float* snap, float dt, float worldTime,
              int zoomKind, int homeIdx, int awayIdx, int controlled);
    void shutdown();

private:
    unsigned prog_ = 0;
    int aPos_ = -1, uMvp_ = -1, uColor_ = -1;
    unsigned cubeBuf_ = 0, quadBuf_ = 0, sphereBuf_ = 0, circleBuf_ = 0, netBuf_ = 0;
    int cubeVerts_ = 0, quadVerts_ = 0, sphereVerts_ = 0, circleVerts_ = 0, netVerts_ = 0;
    int vpW_ = 1280, vpH_ = 720;
    float vp_[16], mvp_[16];

    // مشهد ثابت
    struct Building { float x, z, w, d, h; unsigned color; };
    struct Person { float x, y, z, phase; unsigned color; };
    Building buildings_[18];
    int nBuildings_ = 0;
    Person crowd_[180];
    int nCrowd_ = 0;
    float chairs_[6][3];
    float ballRotX_ = 0.f, ballRotZ_ = 0.f;

    void buildMeshes();
    void buildScene();
    void setModel(float* m, float x, float y, float z, float rx, float ry, float rz,
                  float sx, float sy, float sz);
    void draw(unsigned buf, int count, const float* model,
              float r, float g, float b, float a, bool lines);
    void drawWorld(const float* snap, float worldTime, int homeIdx, int awayIdx, int controlled);
    void drawGoals(float* m, const float* snap, float worldTime);
    void drawPlayers(const float* snap, float* m, int homeIdx, int awayIdx, int controlled,
                     float worldTime);
    void drawBall(const float* snap, float* m);
    void computeCamera(const float* snap, int zoomKind, int controlled, float worldTime,
                       float* eye, float* tgt, float* proj);
};
