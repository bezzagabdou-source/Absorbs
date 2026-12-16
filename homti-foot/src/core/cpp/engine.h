#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Create/reset the street simulation. Coordinates are meters in the street plane.
void engine_create(void);
// Reset after a score: ball at center and player at the home kick-off mark.
void engine_reset(void);
// Advance one render frame; internally integrates at 60 Hz with bounded catch-up.
void engine_update(double frame_delta_seconds, float move_x, float move_y, int sprint);
// Returns eight floats: player x/z, player vx/vz, ball x/z, ball vx/vz.
const float* engine_state_ptr(void);
// Apply a pass (0) or shot (1) with charge [0,1].
void engine_kick(int shot, float charge);

#ifdef __cplusplus
}
#endif
