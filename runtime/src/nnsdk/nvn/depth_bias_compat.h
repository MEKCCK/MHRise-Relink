#pragma once
#include <vulkan/vulkan_core.h>

namespace nvn::depth_bias_compat {
// A floating-point replacement must keep the guest's fixed D24 bias units.
bool force_unorm(VkFormat guest, VkFormat attachment);
void set(VkCommandBuffer, const float (&bias)[3], bool unorm,
         PFN_vkCmdSetDepthBias ordinary, PFN_vkCmdSetDepthBias2EXT extended);
}
