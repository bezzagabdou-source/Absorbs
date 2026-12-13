#pragma once
// REDER BALL — public C API (used by JNI on Android and by tests on desktop).
#ifdef __cplusplus
extern "C" {
#endif

void* rb_create(void);
void  rb_destroy(void* ctx);
void  rb_reset(void* ctx, int teamA, int teamB);
void  rb_step(void* ctx, float dt);
void  rb_set_input(void* ctx, float mx, float my,
                   int shoot, float power, int passBtn, int skillBtn,
                   int tackleBtn, int sprintBtn);
void  rb_set_controlled(void* ctx, int playerIndex);
int   rb_pack_snapshot(void* ctx, float* out, int cap);
int   rb_poll_events(void* ctx, int* outTypes, int* outTeams, int* outPlayers,
                     float* outPowers, int cap);
float rb_score_a(void* ctx);
float rb_score_b(void* ctx);
float rb_clock(void* ctx);
int   rb_state(void* ctx);
const char* rb_version(void);

#ifdef __cplusplus
}
#endif
