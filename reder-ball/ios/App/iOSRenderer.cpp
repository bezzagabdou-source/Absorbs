// REDER BALL — iOS renderer (OpenGL ES 2.0, C++). Port of the Android Java renderer:
// striped pitch, Algerian street buildings, stands + crowd, shaking goal nets,
// procedural players (limbs/hair/eyes/sweat), rotating ball, broadcast + cinematic camera.
#include "iOSRenderer.h"
#include "mat4.h"
#include "reder/engine.h"

#ifdef __APPLE__
#include <OpenGLES/ES2/gl.h>
#include <OpenGLES/ES2/glext.h>
#else
#include <GLES2/gl2.h>
#endif

#include <cmath>
#include <cstring>
#include <vector>
#include <cstdlib>

using namespace rb;

namespace {
constexpr float HALF_L = 32.f, HALF_W = 21.f;
constexpr float GOAL_HW = 3.2f, GOAL_H = 2.25f;

unsigned compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = GL_FALSE;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    return ok ? s : 0;
}

unsigned makeBuffer(const float* data, size_t floats) {
    GLuint b = 0;
    glGenBuffers(1, &b);
    glBindBuffer(GL_ARRAY_BUFFER, b);
    glBufferData(GL_ARRAY_BUFFER, floats * sizeof(float), data, GL_STATIC_DRAW);
    return b;
}
} // namespace

// ---------------------------------------------------------------- meshes
void iOSRenderer::buildMeshes() {
    // unit cube (36 verts)
    static const float c[] = {
        .5f,-.5f,-.5f, .5f,.5f,-.5f, .5f,.5f,.5f,  .5f,-.5f,-.5f, .5f,.5f,.5f, .5f,-.5f,.5f,
        -.5f,-.5f,.5f, -.5f,.5f,.5f, -.5f,.5f,-.5f,  -.5f,-.5f,.5f, -.5f,.5f,-.5f, -.5f,-.5f,-.5f,
        -.5f,.5f,-.5f, -.5f,.5f,.5f, .5f,.5f,.5f,  -.5f,.5f,-.5f, .5f,.5f,.5f, .5f,.5f,-.5f,
        -.5f,-.5f,.5f, -.5f,-.5f,-.5f, .5f,-.5f,-.5f,  -.5f,-.5f,.5f, .5f,-.5f,-.5f, .5f,-.5f,.5f,
        -.5f,-.5f,.5f, .5f,-.5f,.5f, .5f,.5f,.5f,  -.5f,-.5f,.5f, .5f,.5f,.5f, -.5f,.5f,.5f,
        .5f,-.5f,-.5f, -.5f,-.5f,-.5f, -.5f,.5f,-.5f,  .5f,-.5f,-.5f, -.5f,.5f,-.5f, .5f,.5f,-.5f,
    };
    cubeBuf_ = makeBuffer(c, sizeof(c) / sizeof(float));
    cubeVerts_ = 36;

    static const float q[] = { -.5f,0,-.5f, .5f,0,-.5f, .5f,0,.5f,  -.5f,0,-.5f, .5f,0,.5f, -.5f,0,.5f };
    quadBuf_ = makeBuffer(q, 18);
    quadVerts_ = 6;

    // sphere
    std::vector<float> sp;
    const int ST = 10, SL = 14;
    auto sph = [](float th, float ph, float* o) {
        o[0] = 0.5f * std::sin(th) * std::cos(ph);
        o[1] = 0.5f * std::cos(th);
        o[2] = 0.5f * std::sin(th) * std::sin(ph);
    };
    for (int i = 0; i < ST; ++i) {
        float t0 = 3.14159265f * i / ST, t1 = 3.14159265f * (i + 1) / ST;
        for (int j = 0; j < SL; ++j) {
            float p0 = 6.2831853f * j / SL, p1 = 6.2831853f * (j + 1) / SL;
            float a[3], b[3], cc[3], d[3];
            sph(t0, p0, a); sph(t1, p0, b); sph(t1, p1, cc); sph(t0, p1, d);
            for (float* v : {a, b, cc, a, cc, d}) sp.insert(sp.end(), v, v + 3);
        }
    }
    sphereBuf_ = makeBuffer(sp.data(), sp.size());
    sphereVerts_ = (int)sp.size() / 3;

    float circ[65 * 3];
    for (int i = 0; i <= 64; ++i) {
        float a = 6.2831853f * i / 64;
        circ[i * 3] = std::cos(a); circ[i * 3 + 1] = 0; circ[i * 3 + 2] = std::sin(a);
    }
    circleBuf_ = makeBuffer(circ, 65 * 3);
    circleVerts_ = 65;

    // goal net grid
    std::vector<float> nl;
    float depth = 1.6f;
    for (float z = -GOAL_HW; z <= GOAL_HW + .01f; z += 0.4f) {
        nl.insert(nl.end(), {0.f, 0.f, z, 0.f, GOAL_H, z});
        nl.insert(nl.end(), {depth, 0.f, z, depth, GOAL_H, z});
    }
    for (float y = 0; y <= GOAL_H + .01f; y += 0.37f) {
        nl.insert(nl.end(), {0.f, y, -GOAL_HW, 0.f, y, GOAL_HW});
        nl.insert(nl.end(), {depth, y, -GOAL_HW, depth, y, GOAL_HW});
    }
    for (float z : {-GOAL_HW, GOAL_HW}) {
        for (float y = 0; y <= GOAL_H + .01f; y += 0.37f)
            nl.insert(nl.end(), {0.f, y, z, depth, y, z});
        for (float d0 = 0; d0 <= depth + .01f; d0 += 0.4f)
            nl.insert(nl.end(), {d0, 0.f, z, d0, GOAL_H, z});
    }
    for (float d0 = 0; d0 <= depth + .01f; d0 += 0.4f)
        nl.insert(nl.end(), {d0, GOAL_H, -GOAL_HW, d0, GOAL_H, GOAL_HW});
    netBuf_ = makeBuffer(nl.data(), nl.size());
    netVerts_ = (int)nl.size() / 3;
}

void iOSRenderer::buildScene() {
    std::srand(20261213);
    auto rnd = [] { return (float)std::rand() / (float)RAND_MAX; };
    static const unsigned cols[] = {0xF2E8D5, 0xE8DCC2, 0xEAD9B0, 0xF5F0E6, 0xE4D5B7, 0xF0E3C8};
    nBuildings_ = 0;
    for (int side = 0; side < 4 && nBuildings_ < 18; ++side) {
        int per = side < 2 ? 5 : 4;
        for (int i = 0; i < per && nBuildings_ < 18; ++i) {
            Building& b = buildings_[nBuildings_++];
            float t = (i - (per - 1) / 2.f) * 11.f + rnd() * 2.f;
            float depth = 8.f + rnd() * 4.f;
            b.w = 9.f + rnd() * 3.f;
            b.d = depth;
            b.h = 7.f + rnd() * 8.f;
            b.color = cols[std::rand() % 6];
            if (side == 0) { b.x = t; b.z = -(HALF_W + 14.f + depth / 2); }
            else if (side == 1) { b.x = t; b.z = (HALF_W + 14.f + depth / 2); }
            else if (side == 2) { b.x = -(HALF_L + 14.f + depth / 2); b.z = t; }
            else { b.x = (HALF_L + 14.f + depth / 2); b.z = t; }
        }
    }
    static const unsigned shirt[] = {0xD51B24, 0xC8102E, 0xF4C20D, 0x0B7A3B, 0xFFFFFF,
        0x1E88E5, 0x2E7D32, 0x6A1B9A, 0xF57C00, 0x111111, 0x00838F};
    nCrowd_ = 0;
    for (int side = 0; side < 2; ++side) {
        float zBase = side == 0 ? -(HALF_W + 4.6f) : (HALF_W + 4.6f);
        for (int row = 0; row < 3; ++row)
            for (int i = 0; i < 30 && nCrowd_ < 180; ++i) {
                Person& p = crowd_[nCrowd_++];
                p.x = -HALF_L + 2.f + i * 2.1f + rnd() * .5f;
                p.z = zBase + (side == 0 ? -1.f : 1.f) * row * 1.35f;
                p.y = 1.05f + row * 0.62f;
                p.color = shirt[std::rand() % 11];
                p.phase = rnd() * 6.28f;
            }
    }
    int si = 0;
    for (int side = 0; side < 2; ++side) {
        float zBase = side == 0 ? -(HALF_W + 4.6f) : (HALF_W + 4.6f);
        for (int row = 0; row < 3; ++row) {
            chairs_[si][0] = 0.f;
            chairs_[si][1] = 0.72f + row * 0.62f;
            chairs_[si][2] = zBase + (side == 0 ? -1.f : 1.f) * row * 1.35f;
            ++si;
        }
    }
}

bool iOSRenderer::init() {
    const char* vs =
        "attribute vec3 aPos; uniform mat4 uMVP; void main(){ gl_Position = uMVP*vec4(aPos,1.0); }";
    const char* fs =
        "precision mediump float; uniform vec4 uColor; void main(){ gl_FragColor = uColor; }";
    unsigned v = compileShader(GL_VERTEX_SHADER, vs);
    unsigned f = compileShader(GL_FRAGMENT_SHADER, fs);
    if (!v || !f) return false;
    prog_ = glCreateProgram();
    glAttachShader(prog_, v);
    glAttachShader(prog_, f);
    glLinkProgram(prog_);
    aPos_ = glGetAttribLocation(prog_, "aPos");
    uMvp_ = glGetUniformLocation(prog_, "uMVP");
    uColor_ = glGetUniformLocation(prog_, "uColor");
    buildMeshes();
    buildScene();
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.53f, 0.72f, 0.92f, 1.f);
    return true;
}

void iOSRenderer::resize(int w, int h) {
    vpW_ = w > 0 ? w : 1;
    vpH_ = h > 0 ? h : 1;
    glViewport(0, 0, vpW_, vpH_);
}

void iOSRenderer::shutdown() {}

// ---------------------------------------------------------------- helpers
void iOSRenderer::setModel(float* m, float x, float y, float z,
                           float rx, float ry, float rz, float sx, float sy, float sz) {
    m4Identity(m);
    m4Translate(m, x, y, z);
    if (rx) m4Rotate(m, rx, 1, 0, 0);
    if (ry) m4Rotate(m, ry, 0, 1, 0);
    if (rz) m4Rotate(m, rz, 0, 0, 1);
    m4Scale(m, sx, sy, sz);
}

void iOSRenderer::draw(unsigned buf, int count, const float* model,
                       float r, float g, float b, float a, bool lines) {
    m4Mul(mvp_, vp_, model);
    glUseProgram(prog_);
    glUniformMatrix4fv(uMvp_, 1, GL_FALSE, mvp_);
    glUniform4f(uColor_, r, g, b, a);
    glBindBuffer(GL_ARRAY_BUFFER, buf);
    glEnableVertexAttribArray(aPos_);
    glVertexAttribPointer(aPos_, 3, GL_FLOAT, GL_FALSE, 0, (const void*)0);
    if (lines) glLineWidth(3.f);
    glDrawArrays(lines ? GL_LINES : GL_TRIANGLES, 0, count);
}

// ---------------------------------------------------------------- camera
void iOSRenderer::computeCamera(const float* snap, int zoomKind, int controlled,
                                float worldTime, float* eye, float* tgt, float* proj) {
    float bx = snap[5], bz = snap[7];
    float cx = snap[14 + controlled * 9], cz = snap[14 + controlled * 9 + 2];
    if (zoomKind == 2) {
        float goalX = (std::fabs(bx) < 4.f) ? (bx >= 0 ? HALF_L : -HALF_L)
                                            : (bx > 0 ? HALF_L : -HALF_L);
        float ang = worldTime * 0.9f;
        eye[0] = goalX + (goalX > 0 ? -6.f : 6.f) + std::cos(ang) * 5.f;
        eye[1] = 2.6f;
        eye[2] = std::sin(ang) * 5.f;
        tgt[0] = goalX * 0.92f; tgt[1] = 1.2f; tgt[2] = 0.f;
        m4Perspective(proj, 34.f, vpW_ / (float)vpH_, 0.1f, 400.f);
        return;
    }
    if (zoomKind == 1) {
        float facing = snap[14 + controlled * 9 + 3];
        float fx = std::cos(facing), fz = std::sin(facing);
        eye[0] = cx - fx * 3.2f + 0.6f;
        eye[1] = 1.85f;
        eye[2] = cz - fz * 3.2f + 0.6f;
        tgt[0] = cx + fx * 0.5f; tgt[1] = 1.5f; tgt[2] = cz + fz * 0.5f;
        m4Perspective(proj, 34.f, vpW_ / (float)vpH_, 0.1f, 400.f);
        return;
    }
    float camX = bx * 0.72f;
    float dist = 26.f + std::fabs(bz) * 0.25f;
    eye[0] = camX; eye[1] = 13.5f; eye[2] = dist;
    tgt[0] = camX * 0.9f + bx * 0.1f; tgt[1] = 1.2f; tgt[2] = bz * 0.35f;
    float nearGoal = std::max(0.f, (std::fabs(bx) - 20.f) / 12.f);
    eye[1] -= nearGoal * 3.5f;
    eye[2] -= nearGoal * 7.f;
    m4Perspective(proj, 52.f, vpW_ / (float)vpH_, 0.1f, 400.f);
}

// ---------------------------------------------------------------- frame
void iOSRenderer::draw(const float* snap, float dt, float worldTime,
                       int zoomKind, int homeIdx, int awayIdx, int controlled) {
    (void)dt;
    float eye[3], tgt[3], proj[16], view[16];
    computeCamera(snap, zoomKind, controlled, worldTime, eye, tgt, proj);
    m4LookAt(view, eye[0], eye[1], eye[2], tgt[0], tgt[1], tgt[2]);
    m4Mul(vp_, proj, view);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawWorld(snap, worldTime, homeIdx, awayIdx, controlled);
}

void iOSRenderer::drawWorld(const float* snap, float worldTime,
                            int homeIdx, int awayIdx, int controlled) {
    float m[16];
    // asphalt
    setModel(m, 0, -0.02f, 0, 0, 0, 0, 140, 1, 140);
    draw(quadBuf_, quadVerts_, m, .24f, .24f, .26f, 1, false);
    // grass stripes
    for (int i = 0; i < 16; ++i) {
        float x = -HALF_L + (i + .5f) * (HALF_L * 2 / 16.f);
        float g = (i % 2 == 0) ? .54f : .50f;
        setModel(m, x, 0.005f, 0, 0, 0, 0, HALF_L * 2 / 16.f, 1, HALF_W * 2);
        draw(quadBuf_, quadVerts_, m, .13f, g, .12f, 1, false);
    }
    float lw = .16f, ly = .02f, w = .95f;
    setModel(m, 0, ly, -HALF_W, 0, 0, 0, HALF_L * 2, 1, lw); draw(quadBuf_, 6, m, w, w, w, 1, false);
    setModel(m, 0, ly, HALF_W, 0, 0, 0, HALF_L * 2, 1, lw);  draw(quadBuf_, 6, m, w, w, w, 1, false);
    setModel(m, -HALF_L, ly, 0, 0, 0, 0, lw, 1, HALF_W * 2); draw(quadBuf_, 6, m, w, w, w, 1, false);
    setModel(m, HALF_L, ly, 0, 0, 0, 0, lw, 1, HALF_W * 2);  draw(quadBuf_, 6, m, w, w, w, 1, false);
    setModel(m, 0, ly, 0, 0, 0, 0, lw, 1, HALF_W * 2);       draw(quadBuf_, 6, m, w, w, w, 1, false);
    m4Identity(m); m4Translate(m, 0, ly + .005f, 0); m4Scale(m, 6.5f, 1, 6.5f);
    draw(circleBuf_, circleVerts_, m, w, w, w, 1, true);
    // penalty boxes
    setModel(m, -HALF_L + 7, ly, 0, 0, 0, 0, lw, 1, 14);   draw(quadBuf_, 6, m, w, w, w, 1, false);
    setModel(m, -HALF_L + 3.5f, ly, -7, 0, 0, 0, 7, 1, lw); draw(quadBuf_, 6, m, w, w, w, 1, false);
    setModel(m, -HALF_L + 3.5f, ly, 7, 0, 0, 0, 7, 1, lw);  draw(quadBuf_, 6, m, w, w, w, 1, false);
    setModel(m, HALF_L - 7, ly, 0, 0, 0, 0, lw, 1, 14);     draw(quadBuf_, 6, m, w, w, w, 1, false);
    setModel(m, HALF_L - 3.5f, ly, -7, 0, 0, 0, 7, 1, lw);  draw(quadBuf_, 6, m, w, w, w, 1, false);
    setModel(m, HALF_L - 3.5f, ly, 7, 0, 0, 0, 7, 1, lw);   draw(quadBuf_, 6, m, w, w, w, 1, false);

    // buildings + windows + lamps
    for (int i = 0; i < nBuildings_; ++i) {
        const Building& b = buildings_[i];
        setModel(m, b.x, b.h / 2, b.z, 0, 0, 0, b.w, b.h, b.d);
        draw(cubeBuf_, cubeVerts_, m,
             ((b.color >> 16) & 255) / 255.f, ((b.color >> 8) & 255) / 255.f,
             (b.color & 255) / 255.f, 1, false);
        bool faceZ = std::fabs(b.z) > std::fabs(b.x);
        float fx = faceZ ? b.x : (b.x > 0 ? b.x - b.w / 2 - .02f : b.x + b.w / 2 + .02f);
        float fz = faceZ ? (b.z > 0 ? b.z - b.d / 2 - .02f : b.z + b.d / 2 + .02f) : b.z;
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 4; ++col) {
                float u = (col - 1.5f) * (b.w / 5.f);
                float v = 2.2f + row * ((b.h - 3.f) / 3.f);
                if (v > b.h - 1.2f) continue;
                if (faceZ) setModel(m, b.x + u, v, fz, 0, 0, 0, .9f, 1.3f, .06f);
                else setModel(m, fx, v, b.z + u, 0, 0, 0, .06f, 1.3f, .9f);
                draw(cubeBuf_, cubeVerts_, m, .10f, .14f, .18f, 1, false);
                if (faceZ) setModel(m, b.x + u, v - .85f, fz, 0, 0, 0, 1.1f, .18f, .14f);
                else setModel(m, fx, v - .85f, b.z + u, 0, 0, 0, .14f, .18f, 1.1f);
                draw(cubeBuf_, cubeVerts_, m, .16f, .36f, .34f, 1, false);
            }
    }
    for (int i = -2; i <= 2; ++i) {
        setModel(m, i * 14.f, 3.f, -(HALF_W + 8.f), 0, 0, 0, .22f, 6, .22f);
        draw(cubeBuf_, cubeVerts_, m, .2f, .2f, .22f, 1, false);
        setModel(m, i * 14.f, 6.2f, -(HALF_W + 7.6f), 0, 0, 0, 1.6f, .2f, .5f);
        draw(cubeBuf_, cubeVerts_, m, .85f, .8f, .55f, 1, false);
        setModel(m, i * 14.f, 6.05f, -(HALF_W + 7.6f), 0, 0, 0, .9f, .22f, .4f);
        draw(cubeBuf_, cubeVerts_, m, 1, .95f, .6f, 1, false);
    }

    // stands + chairs + crowd
    for (int side = 0; side < 2; ++side) {
        float z = side == 0 ? -(HALF_W + 5.4f) : (HALF_W + 5.4f);
        for (int row = 0; row < 3; ++row) {
            float zz = z + (side == 0 ? -1.f : 1.f) * row * 1.35f;
            setModel(m, 0, .36f + row * .62f, zz, 0, 0, 0, HALF_L * 2 + 4, .72f + row * .62f, 1.35f);
            draw(cubeBuf_, cubeVerts_, m, .52f, .5f, .47f, 1, false);
        }
    }
    for (auto& cs : chairs_) {
        setModel(m, cs[0], cs[1] + .2f, cs[2], 0, 0, 0, HALF_L * 2 + 2, .12f, .8f);
        draw(cubeBuf_, cubeVerts_, m, .75f, .16f, .14f, 1, false);
    }
    bool cheering = snap[3] == 2.f; // GameState::Goal == 2
    for (int i = 0; i < nCrowd_; ++i) {
        const Person& p = crowd_[i];
        float bob = std::sin(worldTime * 3.1f + p.phase) * .07f;
        if (cheering) bob = std::fabs(std::sin(worldTime * 9.f + p.phase)) * .45f;
        float y = p.y + bob + (cheering ? .3f : 0.f);
        setModel(m, p.x, y, p.z, 0, 0, 0, .42f, .62f, .3f);
        draw(cubeBuf_, cubeVerts_, m, ((p.color >> 16) & 255) / 255.f,
             ((p.color >> 8) & 255) / 255.f, (p.color & 255) / 255.f, 1, false);
        setModel(m, p.x, y + .42f, p.z, 0, 0, 0, .26f, .26f, .26f);
        draw(sphereBuf_, sphereVerts_, m, .85f, .66f, .5f, 1, false);
    }

    drawGoals(m, snap, worldTime);
    drawPlayers(snap, m, homeIdx, awayIdx, controlled, worldTime);
    drawBall(snap, m);
}

void iOSRenderer::drawGoals(float* m, const float* snap, float worldTime) {
    float netShake = snap[12];
    for (int side = 0; side < 2; ++side) {
        float gx = side == 0 ? -HALF_L : HALF_L;
        setModel(m, gx, GOAL_H / 2, -GOAL_HW, 0, 0, 0, .12f, GOAL_H, .12f);
        draw(cubeBuf_, cubeVerts_, m, .96f, .96f, .96f, 1, false);
        setModel(m, gx, GOAL_H / 2, GOAL_HW, 0, 0, 0, .12f, GOAL_H, .12f);
        draw(cubeBuf_, cubeVerts_, m, .96f, .96f, .96f, 1, false);
        setModel(m, gx, GOAL_H, 0, 0, 0, 0, .12f, .12f, GOAL_HW * 2);
        draw(cubeBuf_, cubeVerts_, m, .96f, .96f, .96f, 1, false);
        m4Identity(m);
        m4Translate(m, gx, 0, 0);
        if (side == 0) m4Rotate(m, 180, 0, 1, 0);
        float sh = netShake * .12f * std::sin(worldTime * 46.f);
        m4Translate(m, sh, sh * .4f, sh * .7f);
        draw(netBuf_, netVerts_, m, .92f, .94f, .97f, .85f, true);
    }
}

namespace {
// local matrix copy helpers for player rig
void limb(const float* body, float* out, float px, float py, float deg,
          float sx, float sy, float sz, float* mvp) {
    std::memcpy(out, body, 16 * sizeof(float));
    m4Translate(out, px, py, 0);
    m4Rotate(out, deg, 1, 0, 0);
    m4Translate(out, 0, -sy / 2.f, 0);
    m4Scale(out, sx, sy, sz);
    (void)mvp;
}
} // namespace

void iOSRenderer::drawPlayers(const float* snap, float* m, int homeIdx, int awayIdx,
                              int controlled, float worldTime) {
    int n = (int)snap[13];
    for (int i = 0; i < n && i < 10; ++i) {
        int o = 14 + i * 9;
        float px = snap[o], pz = snap[o + 2];
        float facing = snap[o + 3];
        int anim = (int)snap[o + 4];
        float phase = snap[o + 5];
        bool isHome = snap[o + 6] == 0.f;
        bool keeper = snap[o + 7] == 1.f;

        // shadow
        m4Identity(m); m4Translate(m, px, .03f, pz); m4Scale(m, 1.15f, 1, .75f);
        draw(circleBuf_, circleVerts_, m, 0, 0, 0, .35f, true);
        // controlled ring
        if (i == controlled) {
            m4Identity(m); m4Translate(m, px, .05f, pz); m4Scale(m, .85f, 1, .85f);
            draw(circleBuf_, circleVerts_, m, 1, .85f, .1f, .95f, true);
        }

        // kit colors (use team index only — palette chosen by caller-side clubs)
        unsigned kitCol = 0xD51B24, shortCol = 0xFFFFFF;
        if (!isHome) kitCol = 0xC8102E, shortCol = 0x111111;
        if (keeper) kitCol = 0x00A86B, shortCol = 0x111111;
        float kr = ((kitCol >> 16) & 255) / 255.f, kg = ((kitCol >> 8) & 255) / 255.f,
              kb = (kitCol & 255) / 255.f;
        float sr = ((shortCol >> 16) & 255) / 255.f, sg = ((shortCol >> 8) & 255) / 255.f,
              sb = (shortCol & 255) / 255.f;

        float fallAng = 0;
        if (anim == 5) fallAng = 1.45f;      // ANIM_FALL
        else if (anim == 6) fallAng = .7f;   // ANIM_GETUP

        float body[16];
        m4Identity(body);
        m4Translate(body, px, .95f, pz);
        m4Rotate(body, -facing * 57.29578f, 0, 1, 0);
        if (fallAng > 0) m4Rotate(body, fallAng * 57.29578f, 0, 0, 1);

        float legSwing = 0, armSwing = 0;
        if (anim == 1 || anim == 2) {
            float amp = anim == 2 ? 55.f : 38.f;
            legSwing = std::sin(phase) * amp;
            armSwing = -legSwing * .8f;
        } else if (anim == 3) { legSwing = 65.f; armSwing = -30.f; }
        else if (anim == 4) { legSwing = 80.f; }
        else if (anim == 0) { legSwing = std::sin(worldTime * 2.f) * 3.f; }
        else if (anim == 7) { armSwing = -150.f; legSwing = std::sin(phase * 2) * 25.f; }
        else if (anim == 8) { armSwing = -95.f; legSwing = 30.f; }
        else if (anim == 9) { legSwing = std::sin(phase * 2) * 30.f; }

        float part[16];
        // legs (hip pivot at body origin)
        limb(body, part, .14f, 0, legSwing, .17f, .85f, .19f, nullptr);
        draw(cubeBuf_, cubeVerts_, part, .10f, .10f, .10f, 1, false);
        limb(body, part, -.14f, 0, -legSwing, .17f, .85f, .19f, nullptr);
        draw(cubeBuf_, cubeVerts_, part, .10f, .10f, .10f, 1, false);
        // boots
        for (float sgn : {1.f, -1.f}) {
            std::memcpy(part, body, 16 * sizeof(float));
            m4Translate(part, .14f * sgn, -.85f, 0);
            m4Rotate(part, sgn > 0 ? legSwing : -legSwing, 1, 0, 0);
            m4Translate(part, .06f, -.04f, .05f);
            m4Scale(part, .19f, .13f, .32f);
            draw(cubeBuf_, cubeVerts_, part, 1, .85f, .1f, 1, false);
        }
        // shorts
        std::memcpy(part, body, 16 * sizeof(float));
        m4Translate(part, 0, -.28f, 0); m4Scale(part, .46f, .34f, .3f);
        draw(cubeBuf_, cubeVerts_, part, sr, sg, sb, 1, false);
        // torso + chest band
        std::memcpy(part, body, 16 * sizeof(float));
        m4Translate(part, 0, .12f, 0); m4Scale(part, .5f, .62f, .3f);
        draw(cubeBuf_, cubeVerts_, part, kr, kg, kb, 1, false);
        std::memcpy(part, body, 16 * sizeof(float));
        m4Translate(part, 0, .2f, .005f); m4Scale(part, .52f, .14f, .31f);
        draw(cubeBuf_, cubeVerts_, part, sr, sg, sb, 1, false);
        // arms
        for (float sgn : {1.f, -1.f}) {
            limb(body, part, .32f * sgn, .36f, sgn > 0 ? armSwing : -armSwing,
                 .14f, .56f, .15f, nullptr);
            draw(cubeBuf_, cubeVerts_, part, kr, kg, kb, 1, false);
            float fore[16];
            std::memcpy(fore, part, 16 * sizeof(float));
            m4Translate(fore, 0, -.34f, 0); m4Scale(fore, 1.02f, .45f, 1.02f);
            draw(cubeBuf_, cubeVerts_, fore, .87f, .66f, .5f, 1, false);
        }
        // head
        std::memcpy(part, body, 16 * sizeof(float));
        m4Translate(part, 0, .62f, 0); m4Scale(part, .3f, .32f, .3f);
        draw(sphereBuf_, sphereVerts_, part, .87f, .66f, .5f, 1, false);
        // hair (wind sway)
        float hairSway = std::sin(worldTime * 2.4f + phase * .7f) * 8.f;
        std::memcpy(part, body, 16 * sizeof(float));
        m4Translate(part, 0, .72f, -.03f);
        m4Rotate(part, hairSway, 1, 0, 0);
        m4Scale(part, .32f, .22f, .32f);
        draw(sphereBuf_, sphereVerts_, part, .12f, .09f, .06f, 1, false);
        // eyes
        for (float ex : {.08f, -.08f}) {
            std::memcpy(part, body, 16 * sizeof(float));
            m4Translate(part, ex, .64f, .14f); m4Scale(part, .05f, .05f, .05f);
            draw(sphereBuf_, sphereVerts_, part, .08f, .06f, .05f, 1, false);
        }
        // sweat sheen on sprint/kick
        if (anim == 2 || anim == 3) {
            std::memcpy(part, body, 16 * sizeof(float));
            m4Translate(part, 0, .74f, .12f); m4Scale(part, .22f, .05f, .1f);
            draw(sphereBuf_, sphereVerts_, part, .75f, .88f, .95f, .9f, false);
        }
        if (keeper) {
            std::memcpy(part, body, 16 * sizeof(float));
            m4Translate(part, .42f, .05f, .2f); m4Scale(part, .14f, .14f, .14f);
            draw(sphereBuf_, sphereVerts_, part, 1, .9f, .2f, 1, false);
        }
    }
    (void)homeIdx; (void)awayIdx;
}

void iOSRenderer::drawBall(const float* snap, float* m) {
    float bx = snap[5], by = snap[6], bz = snap[7];
    ballRotX_ += (snap[10] / .11f) * .016f;
    ballRotZ_ -= (snap[8] / .11f) * .016f;
    m4Identity(m);
    m4Translate(m, bx, by, bz);
    m4Rotate(m, ballRotX_ * 57.29578f, 1, 0, 0);
    m4Rotate(m, ballRotZ_ * 57.29578f, 0, 0, 1);
    m4Scale(m, .22f, .22f, .22f);
    draw(sphereBuf_, sphereVerts_, m, .97f, .97f, .97f, 1, false);
    static const float patches[6][3] = {
        {.5f,0,0},{-.5f,0,0},{0,.5f,0},{0,-.5f,0},{0,0,.5f},{0,0,-.5f}};
    for (auto& p : patches) {
        float pm[16];
        std::memcpy(pm, m, 16 * sizeof(float));
        m4Translate(pm, p[0] * .92f, p[1] * .92f, p[2] * .92f);
        m4Scale(pm, .42f, .42f, .42f);
        draw(sphereBuf_, sphereVerts_, pm, .08f, .08f, .09f, 1, false);
    }
    m4Identity(m); m4Translate(m, bx, .04f, bz); m4Scale(m, .34f, 1, .34f);
    draw(circleBuf_, circleVerts_, m, 0, 0, 0, .4f, true);
}
