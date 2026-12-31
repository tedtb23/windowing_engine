#ifndef WE_BILLBOARD_SYSTEM
#define WE_BILLBOARD_SYSTEM

#include "we_device.hpp"
#include "we_pipeline.hpp"
#include "we_frame_info.hpp"

#include <memory>
#include <vulkan/vulkan_core.h>

namespace we {
class WeBillboardSystem {
public:
  WeBillboardSystem(WeDevice &device, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout);
  ~WeBillboardSystem();

  WeBillboardSystem(const WeBillboardSystem &) = delete;
  WeBillboardSystem &operator=(const WeBillboardSystem &) = delete;

  void update(WeFrameInfo& frameInfo, GlobalUbo& ubo);
  void render(WeFrameInfo& frameInfo);

private:
  void createPipelineLayout(VkDescriptorSetLayout globalSetLayout);
  void createPipeline(VkRenderPass renderPass);

  WeDevice &weDevice;
  std::unique_ptr<WePipeline> wePipeline;
  VkPipelineLayout pipelineLayout;
};
} // namespace we

#endif
