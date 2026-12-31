#ifndef WE_3D_SYSTEM
#define WE_3D_SYSTEM

#include "we_device.hpp"
#include "we_pipeline.hpp"
#include "we_frame_info.hpp"

#include <memory>
#include <vulkan/vulkan_core.h>

namespace we {
class We3dSystem {
public:
  We3dSystem(WeDevice &device, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout);
  ~We3dSystem();

  We3dSystem(const We3dSystem &) = delete;
  We3dSystem &operator=(const We3dSystem &) = delete;

  void renderSimObjects(WeFrameInfo& frameInfo);

private:
  void createPipelineLayout(VkDescriptorSetLayout globalSetLayout);
  void createPipeline(VkRenderPass renderPass);

  WeDevice &weDevice;
  std::unique_ptr<WePipeline> wePipeline;
  VkPipelineLayout pipelineLayout;
};
} // namespace we

#endif
