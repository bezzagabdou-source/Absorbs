#include "../src/core/cpp/engine.h"

#include <cassert>
#include <cmath>

int main() {
  engine_create();
  const float* initial = engine_state_ptr();
  assert(std::abs(initial[0] + 1.0F) < 0.001F);
  for (int frame = 0; frame < 60; ++frame) engine_update(1.0 / 60.0, 1.0F, 0.0F, 1);
  const float* moving = engine_state_ptr();
  assert(std::isfinite(moving[0]));
  assert(moving[0] > -1.0F);
  engine_kick(1, 0.75F);
  assert(engine_state_ptr()[7] < -8.0F);
  engine_reset();
  const float* reset = engine_state_ptr();
  assert(std::abs(reset[4]) < 0.001F);
  assert(std::abs(reset[5] - 0.3F) < 0.001F);
  for (int frame = 0; frame < 60; ++frame) engine_update(1.0 / 60.0, 0.0F, -1.0F, 0);
  assert(engine_state_ptr()[1] < 3.4F);
  return 0;
}
