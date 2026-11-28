#pragma once
#include <vulkan/vulkan_core.h>

namespace nvn::sampler_compat {
struct Lod { float min, max, bias; };
// MHGU sampler semantics, with Rise's queried device limits.
Lod lod(bool mipmapped, float min, float max, float bias, float max_bias);
}
