#ifndef WE_RENDER_SYSTEM
#define WE_RENDER_SYSTEM

#include "we_device.hpp"
#include "we_game_object.hpp"
#include "we_pipeline.hpp"
#include "we_frame_info.hpp"

#include <memory>
#include <vector>
#include <vulkan/vulkan_core.h>

namespace we {
class WeRenderSystem {
public:
  WeRenderSystem(WeDevice &device, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout);
  ~WeRenderSystem();

  WeRenderSystem(const WeRenderSystem &) = delete;
  WeRenderSystem &operator=(const WeRenderSystem &) = delete;

  void renderGameObjects(WeFrameInfo& frameInfo,
                         std::vector<WeGameObject> &gameObjects);

private:
  void createPipelineLayout(VkDescriptorSetLayout globalSetLayout);
  void createPipeline(VkRenderPass renderPass);

  WeDevice &weDevice;
  std::unique_ptr<WePipeline> wePipeline;
  VkPipelineLayout pipelineLayout;
};
} // namespace we

#endif
