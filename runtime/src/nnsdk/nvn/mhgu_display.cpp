#include "nnsdk/nvn/mhgu_display.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace nvn::mhgu_display {
bool content_point(float &x, float &y, VkExtent2D screen, VkRect2D picture) {
    if (!std::isfinite(x) || !std::isfinite(y) || x < 0 || x > 1 || y < 0 || y > 1
            || !screen.width || !screen.height || !picture.extent.width || !picture.extent.height) return false;
    const float px = x * screen.width - picture.offset.x, py = y * screen.height - picture.offset.y;
    if (px < 0 || py < 0 || px > picture.extent.width || py > picture.extent.height) return false;
    x = px / picture.extent.width; y = py / picture.extent.height;
    return true;
}
VkViewport viewport(VkViewport v) {
    if (!std::isfinite(v.x)) v.x = 0;
    if (!std::isfinite(v.y)) v.y = 0;
    if (!std::isfinite(v.width) || v.width <= 0) v.width = 1;
    if (!std::isfinite(v.height) || v.height == 0) v.height = 1;
    v.y += v.height;
    v.height = -v.height;
    v.minDepth = std::isfinite(v.minDepth) ? std::clamp(v.minDepth, 0.f, 1.f) : 0.f;
    v.maxDepth = std::isfinite(v.maxDepth) ? std::clamp(v.maxDepth, 0.f, 1.f) : 1.f;
    return v;
}

VkRect2D scissor(VkRect2D v, VkExtent2D fb, VkRect2D area) {
    const int64_t left = std::max<int64_t>({0, v.offset.x, area.offset.x});
    const int64_t top = std::max<int64_t>({0, v.offset.y, area.offset.y});
    const int64_t right = std::min<int64_t>({fb.width, int64_t(v.offset.x) + v.extent.width,
                                          int64_t(area.offset.x) + area.extent.width});
    const int64_t bottom = std::min<int64_t>({fb.height, int64_t(v.offset.y) + v.extent.height,
                                           int64_t(area.offset.y) + area.extent.height});
    if (right <= left || bottom <= top) return {{0, 0}, {0, 0}};
    return {{int32_t(left), int32_t(top)}, {uint32_t(right - left), uint32_t(bottom - top)}};
}
}
