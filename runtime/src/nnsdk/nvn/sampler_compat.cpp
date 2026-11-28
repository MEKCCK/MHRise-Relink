#include "nnsdk/nvn/sampler_compat.h"
#include <algorithm>
#include <cmath>

namespace nvn::sampler_compat {
Lod lod(bool mipmapped, float min, float max, float bias, float max_bias) {
    min = std::isfinite(min) ? std::clamp(min, 0.f, VK_LOD_CLAMP_NONE) : 0.f;
    max = std::isnan(max) ? min : max > 1000.f ? VK_LOD_CLAMP_NONE : max;
    if (!mipmapped) max = min + .25f;
    max = std::max(min, max);
    max_bias = std::isfinite(max_bias) ? std::max(0.f, max_bias) : 0.f;
    bias = std::isfinite(bias) ? std::clamp(bias, -max_bias, max_bias) : 0.f;
    return {min, max, bias};
}
}
