#pragma once
#include <vulkan/vulkan_core.h>

namespace nvn::depth_format_compat {
constexpr VkFormatFeatureFlags required = VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT;
constexpr bool supported(VkFormatFeatureFlags flags) { return (flags & required) == required; }
constexpr VkFormat candidate(VkFormat format, VkFormatFeatureFlags flags) {
    if (supported(flags)) return format;
    switch (format) {
        case VK_FORMAT_D24_UNORM_S8_UINT: case VK_FORMAT_D16_UNORM_S8_UINT: return VK_FORMAT_D32_SFLOAT_S8_UINT;
        case VK_FORMAT_X8_D24_UNORM_PACK32: case VK_FORMAT_D16_UNORM: return VK_FORMAT_D32_SFLOAT;
        default: return format;
    }
}
}
