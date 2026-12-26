#ifndef WE_FRAME_INFO
#define WE_FRAME_INFO

#include "vulkan/vulkan.h"
#include "we_camera.hpp"

namespace we {

struct WeFrameInfo {
  int frameIndex;
  float frameTime;
  VkCommandBuffer commandBuffer;
  WeCamera& camera;
  VkDescriptorSet globalDescriptorSet;
};

} // namespace we

#endif

