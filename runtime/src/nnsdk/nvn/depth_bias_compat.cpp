#include "nnsdk/nvn/depth_bias_compat.h"

namespace nvn::depth_bias_compat {
bool force_unorm(VkFormat guest, VkFormat attachment) {
    return (guest == VK_FORMAT_D24_UNORM_S8_UINT || guest == VK_FORMAT_X8_D24_UNORM_PACK32)
        && (attachment == VK_FORMAT_D32_SFLOAT_S8_UINT || attachment == VK_FORMAT_D32_SFLOAT);
}
void set(VkCommandBuffer cmd, const float (&bias)[3], bool unorm,
         PFN_vkCmdSetDepthBias ordinary, PFN_vkCmdSetDepthBias2EXT extended) {
    if (extended) {
        VkDepthBiasRepresentationInfoEXT rep{VK_STRUCTURE_TYPE_DEPTH_BIAS_REPRESENTATION_INFO_EXT};
        rep.depthBiasRepresentation = unorm ? VK_DEPTH_BIAS_REPRESENTATION_LEAST_REPRESENTABLE_VALUE_FORCE_UNORM_EXT
                                           : VK_DEPTH_BIAS_REPRESENTATION_LEAST_REPRESENTABLE_VALUE_FORMAT_EXT;
        VkDepthBiasInfoEXT info{VK_STRUCTURE_TYPE_DEPTH_BIAS_INFO_EXT};
        info.pNext = &rep;
        info.depthBiasConstantFactor = bias[0]; info.depthBiasClamp = bias[1]; info.depthBiasSlopeFactor = bias[2];
        extended(cmd, &info);
    } else ordinary(cmd, bias[0], bias[1], bias[2]);
}
}
