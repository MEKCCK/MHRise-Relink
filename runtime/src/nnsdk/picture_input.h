#pragma once
#include <cstdint>

// Runtime boundary: normalized Android view coordinates to the displayed game picture.
extern "C" bool nnsdk_game_point(float *x, float *y, uint32_t width, uint32_t height);
