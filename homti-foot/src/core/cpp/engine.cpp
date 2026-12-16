#include "engine.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kFixedDelta = 1.0F / 60.0F;
constexpr float kMaxDelta = 0.1F;
struct State {
  float player_x = -1.0F;
  float player_z = 3.4F;
  float velocity_x = 0.0F;
  float velocity_z = 0.0F;
  float ball_x = -0.35F;
  float ball_z = 2.7F;
  float ball_vx = 0.0F;
  float ball_vz = 0.0F;
};
State g_state;
float g_accumulator = 0.0F;
float g_view[8]{};
float clampf(float value, float low, float high) { return std::clamp(value, low, high); }
void tick(float x, float y, bool sprint) {
  const float magnitude = std::sqrt(x * x + y * y);
  const float normalization = magnitude > 1.0F ? 1.0F / magnitude : 1.0F;
  const float speed = sprint ? 5.5F : 3.35F;
  const float target_x = x * normalization * speed;
  const float target_z = y * normalization * speed;
  const float blend = std::min(1.0F, kFixedDelta * (magnitude > 0.08F ? 11.0F : 16.0F));
  g_state.velocity_x += (target_x - g_state.velocity_x) * blend;
  g_state.velocity_z += (target_z - g_state.velocity_z) * blend;
  g_state.player_x = clampf(g_state.player_x + g_state.velocity_x * kFixedDelta, -4.65F, 4.65F);
  g_state.player_z = clampf(g_state.player_z + g_state.velocity_z * kFixedDelta, -12.8F, 12.8F);
  const float dx = g_state.ball_x - g_state.player_x;
  const float dz = g_state.ball_z - g_state.player_z;
  const float ball_speed = std::sqrt(g_state.ball_vx * g_state.ball_vx + g_state.ball_vz * g_state.ball_vz);
  if (std::sqrt(dx * dx + dz * dz) < 0.88F && ball_speed < 3.8F) {
    const float fx = magnitude > 0.08F ? x / std::max(1.0F, magnitude) : 0.0F;
    const float fz = magnitude > 0.08F ? y / std::max(1.0F, magnitude) : -1.0F;
    const float follow = std::min(1.0F, kFixedDelta * 12.0F);
    g_state.ball_x += (g_state.player_x + fx * 0.64F - g_state.ball_x) * follow;
    g_state.ball_z += (g_state.player_z + fz * 0.64F - g_state.ball_z) * follow;
  } else {
    g_state.ball_x += g_state.ball_vx * kFixedDelta;
    g_state.ball_z += g_state.ball_vz * kFixedDelta;
    const float friction = std::exp(-kFixedDelta * 1.45F);
    g_state.ball_vx *= friction;
    g_state.ball_vz *= friction;
    if (std::abs(g_state.ball_x) > 4.8F) {
      g_state.ball_x = clampf(g_state.ball_x, -4.8F, 4.8F);
      g_state.ball_vx *= -0.58F;
    }
    if (std::abs(g_state.ball_z) > 13.1F) {
      g_state.ball_z = clampf(g_state.ball_z, -13.1F, 13.1F);
      g_state.ball_vz *= -0.62F;
    }
  }
}
void copy_state() {
  g_view[0] = g_state.player_x; g_view[1] = g_state.player_z;
  g_view[2] = g_state.velocity_x; g_view[3] = g_state.velocity_z;
  g_view[4] = g_state.ball_x; g_view[5] = g_state.ball_z;
  g_view[6] = g_state.ball_vx; g_view[7] = g_state.ball_vz;
}
}  // namespace

extern "C" {
void engine_create(void) { g_state = State{}; g_accumulator = 0.0F; copy_state(); }
void engine_reset(void) {
  g_state.player_x = -1.0F; g_state.player_z = 3.4F;
  g_state.velocity_x = 0.0F; g_state.velocity_z = 0.0F;
  g_state.ball_x = 0.0F; g_state.ball_z = 0.3F;
  g_state.ball_vx = 0.0F; g_state.ball_vz = 0.0F;
  g_accumulator = 0.0F; copy_state();
}
void engine_update(double delta, float x, float y, int sprint) {
  const float safe_delta = clampf(static_cast<float>(std::isfinite(delta) ? delta : 0.0), 0.0F, kMaxDelta);
  g_accumulator += safe_delta;
  int count = 0;
  while (g_accumulator >= kFixedDelta && count < 5) {
    tick(clampf(x, -1.0F, 1.0F), clampf(y, -1.0F, 1.0F), sprint != 0);
    g_accumulator -= kFixedDelta;
    ++count;
  }
  if (g_accumulator >= kFixedDelta) g_accumulator = 0.0F;
  copy_state();
}
const float* engine_state_ptr(void) { return g_view; }
void engine_kick(int shot, float charge) {
  const float power = clampf(charge, 0.15F, 1.0F);
  if (shot != 0) {
    g_state.ball_vx = clampf(g_state.player_x * -0.12F, -0.35F, 0.35F) * (5.0F + power * 4.0F);
    g_state.ball_vz = -(8.0F + power * 9.0F);
  } else {
    g_state.ball_vx = g_state.player_x < 0.0F ? 1.15F : -1.15F;
    g_state.ball_vz = -3.8F - power * 2.4F;
  }
  copy_state();
}
}
