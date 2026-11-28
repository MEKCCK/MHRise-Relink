#pragma once
#include <vulkan/vulkan_core.h>

namespace nvn::mhgu_display {
// Adapted from MHGU-Relink runtime/nvn/vulkan/exec.c: set_viewport/scissor_rect.
// Rise keeps its shader translator, attachments and submission ownership.
VkViewport viewport(VkViewport guest);
VkRect2D scissor(VkRect2D guest, VkExtent2D framebuffer, VkRect2D render_area);
bool content_point(float &x, float &y, VkExtent2D screen, VkRect2D picture);
}
