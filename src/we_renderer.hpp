#ifndef WE_RENDERER
#define WE_RENDERER

#include "we_device.hpp"
#include "we_swap_chain.hpp"
#include "we_window.hpp"
#include "we_command_buffers.hpp"

#include <cassert>
#include <memory>
#include <vulkan/vulkan_core.h>

namespace we {
class WeRenderer {
public:
  WeRenderer(WeWindow &window, WeDevice &device);
  ~WeRenderer();

  WeRenderer(const WeRenderer &) = delete;
  WeRenderer &operator=(const WeRenderer &) = delete;

  VkRenderPass getSwapChainRenderPass() const {
    return weSwapChain->getRenderPass();
  }
  float getAspectRatio() const { return weSwapChain->extentAspectRatio(); };
  bool isFrameInProgress() const { return isFrameStarted; };

  VkCommandBuffer getCurrentCommandBuffer() {
    assert(isFrameStarted &&
           "cannot get command buffer when frame not in progress");
    return commandBuffers.getCommandBuffers()[currentFrameIndex];
  };

  int getFrameIndex() const {
    assert(isFrameStarted && "cannot get frame index when frame is not in progress");
    return currentFrameIndex;
  }

  VkCommandBuffer beginFrame();
  void endFrame();
  void beginSwapChainRenderPass(VkCommandBuffer commandBuffer);
  void endSwapChainRenderPass(VkCommandBuffer commandBuffer);

private:
  
  void recreateSwapChain();

  WeWindow &weWindow;
  WeDevice &weDevice;
  std::unique_ptr<WeSwapChain> weSwapChain;
  WeCommandBuffers commandBuffers;

  uint32_t currentImageIndex{0};
  int currentFrameIndex{0};
  bool isFrameStarted{false};
};
} // namespace we

#endif
