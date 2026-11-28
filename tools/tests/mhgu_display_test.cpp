#include "nnsdk/nvn/mhgu_display.h"
#include "nnsdk/nvn/sampler_compat.h"
#include "nnsdk/nvn/depth_bias_compat.h"
#include "nnsdk/nvn/shadow_control.h"
#include "nnsdk/nvn/depth_format_compat.h"
#include <cassert>
#include <limits>

static int ordinary_calls, extended_calls;
static VKAPI_ATTR void VKAPI_CALL ordinary(VkCommandBuffer, float units, float clamp, float slope) {
    assert(units == 2 && clamp == 0 && slope == 3); ++ordinary_calls;
}
static VkDepthBiasRepresentationEXT representation;
static VKAPI_ATTR void VKAPI_CALL extended(VkCommandBuffer, const VkDepthBiasInfoEXT *info) {
    assert(info->depthBiasConstantFactor == 2 && info->depthBiasClamp == 0 && info->depthBiasSlopeFactor == 3);
    auto *rep = static_cast<const VkDepthBiasRepresentationInfoEXT*>(info->pNext);
    assert(rep && !rep->depthBiasExact); representation = rep->depthBiasRepresentation; ++extended_calls;
}

int main() {
    using namespace nvn::mhgu_display;
    auto vp = viewport({10, 20, 1280, 720, -1, 2});
    assert(vp.x == 10 && vp.y == 740 && vp.width == 1280 && vp.height == -720);
    assert(vp.minDepth == 0 && vp.maxDepth == 1);
    vp = viewport({0, 100, 50, -100, .8f, .2f});
    assert(vp.y == 0 && vp.height == 100 && vp.minDepth == .8f && vp.maxDepth == .2f);
    vp = viewport({0, 0, 0, 0, std::numeric_limits<float>::quiet_NaN(), 1});
    assert(vp.width == 1 && vp.height == -1 && vp.minDepth == 0);
    constexpr VkExtent2D fb{1280, 720};
    constexpr VkRect2D full{{0, 0}, fb};
    auto sc = scissor({{-10, -20}, {2000, 2000}}, fb, full);
    assert(sc.offset.x == 0 && sc.offset.y == 0 && sc.extent.width == 1280 && sc.extent.height == 720);
    sc = scissor({{100, 100}, {400, 400}}, fb, {{200, 200}, {200, 100}});
    assert(sc.offset.x == 200 && sc.offset.y == 200 && sc.extent.width == 200 && sc.extent.height == 100);
    sc = scissor({{2000, 0}, {100, 100}}, fb, full);
    assert(sc.extent.width == 0 && sc.extent.height == 0);
    sc = scissor({{1, 1}, {UINT32_MAX, UINT32_MAX}}, fb, full);
    assert(sc.extent.width == 1279 && sc.extent.height == 719);
    using nvn::sampler_compat::lod;
    auto l = lod(true, 20, 3, 9, 2);
    assert(l.min == 20 && l.max == 20 && l.bias == 2); // No invalid minLod > maxLod.
    l = lod(true, 0, 2000, -9, 2);
    assert(l.max == VK_LOD_CLAMP_NONE && l.bias == -2);
    l = lod(false, 2, 10, 0, 2); assert(l.min == 2 && l.max == 2.25f);
    const float nan = std::numeric_limits<float>::quiet_NaN();
    l = lod(true, nan, nan, nan, 2); assert(l.min == 0 && l.max == 0 && l.bias == 0);
    l = lod(true, -5, -10, 0, 2); assert(l.min == 0 && l.max == 0);
    l = lod(true, 0, std::numeric_limits<float>::infinity(), 1, nan);
    assert(l.max == VK_LOD_CLAMP_NONE && l.bias == 0);
    using namespace nvn::depth_bias_compat;
    assert(force_unorm(VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT));
    assert(force_unorm(VK_FORMAT_X8_D24_UNORM_PACK32, VK_FORMAT_D32_SFLOAT));
    assert(!force_unorm(VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT));
    assert(!force_unorm(VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT));
    assert(!force_unorm(VK_FORMAT_D16_UNORM, VK_FORMAT_D32_SFLOAT));
    using namespace nvn::depth_format_compat;
    assert(supported(required) && !supported(VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT));
    assert(!supported(VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT));
    assert(candidate(VK_FORMAT_D24_UNORM_S8_UINT, required) == VK_FORMAT_D24_UNORM_S8_UINT);
    assert(candidate(VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) == VK_FORMAT_D32_SFLOAT_S8_UINT);
    assert(candidate(VK_FORMAT_D16_UNORM, VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) == VK_FORMAT_D32_SFLOAT);
    assert(candidate(VK_FORMAT_X8_D24_UNORM_PACK32, 0) == VK_FORMAT_D32_SFLOAT);
    assert(candidate(VK_FORMAT_D16_UNORM_S8_UINT, 0) == VK_FORMAT_D32_SFLOAT_S8_UINT);
    assert(candidate(VK_FORMAT_D32_SFLOAT, 0) == VK_FORMAT_D32_SFLOAT);
    const float bias[] = {2, 0, 3};
    set(VK_NULL_HANDLE, bias, true, ordinary, nullptr); assert(ordinary_calls == 1);
    set(VK_NULL_HANDLE, bias, true, ordinary, extended);
    assert(extended_calls == 1 && representation == VK_DEPTH_BIAS_REPRESENTATION_LEAST_REPRESENTABLE_VALUE_FORCE_UNORM_EXT);
    set(VK_NULL_HANDLE, bias, false, ordinary, extended);
    assert(extended_calls == 2 && representation == VK_DEPTH_BIAS_REPRESENTATION_LEAST_REPRESENTABLE_VALUE_FORMAT_EXT);
    nvn::shadow_control::Visibility shadow;
    assert(nvn::shadow_control::bindless_arrays(false));
    assert(!nvn::shadow_control::bindless_arrays(true));
    assert(nvn::shadow_control::bindless_arrays(false));
    assert(!nvn::shadow_control::bindless_arrays(true));
    assert(!shadow.update(false));
    assert(!shadow.update(true) && !shadow.update(true));
    assert(shadow.update(false));
    for (int i=0; i<100; ++i) assert(!shadow.update(false));
    assert(!shadow.update(true) && shadow.update(false));
    float x = .5f, y = .5f;
    constexpr VkExtent2D wide{2400, 1080};
    constexpr VkRect2D picture{{240, 0}, {1920, 1080}};
    assert(content_point(x, y, wide, picture) && x == .5f && y == .5f);
    x = .1f; y = 0; assert(content_point(x, y, wide, picture) && x == 0 && y == 0);
    x = .05f; y = .5f; assert(!content_point(x, y, wide, picture)); // Black bars cannot click menus.
    x = nan; assert(!content_point(x, y, wide, picture));
    x = .5f; assert(!content_point(x, y, {0,0}, picture));
}
