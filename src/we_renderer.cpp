#include "we_renderer.hpp"

#include <array>
#include <vulkan/vulkan_core.h>

namespace we {

WeRenderer::WeRenderer(WeWindow &window, WeDevice &device)
    : weWindow{window}, weDevice{device} {
  recreateSwapChain();
  createCommandBuffers();
}

WeRenderer::~WeRenderer() { freeCommandBuffers(); }

void WeRenderer::recreateSwapChain() {
  auto extent = weWindow.getExtent();

  // pause the program through wait events when window width or height is 0
  while (extent.width == 0 || extent.height == 0) {
    extent = weWindow.getExtent();
    glfwWaitEvents();
  }

  // wait until the current swap chain is not being used until creating a new
  // one
  vkDeviceWaitIdle(weDevice.device());

  if (weSwapChain == nullptr) {
    weSwapChain = std::make_unique<WeSwapChain>(weDevice, extent);
  } else {
    std::shared_ptr<WeSwapChain> oldSwapChain = std::move(weSwapChain);
    weSwapChain = std::make_unique<WeSwapChain>(weDevice, extent, oldSwapChain);

    if (!oldSwapChain->compareSwapFormats(*weSwapChain.get())) {
      throw std::runtime_error("swap chain image/depth format has changed");
    }
  }
}

  void WeRenderer::createCommandBuffers() {
    commandBuffers.resize(WeSwapChain::MAX_FRAMES_IN_FLIGHT);

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = weDevice.getCommandPool();
    allocInfo.commandBufferCount = static_cast<uint32_t>(commandBuffers.size());

    if (vkAllocateCommandBuffers(weDevice.device(), &allocInfo,
                                 commandBuffers.data()) != VK_SUCCESS) {
      throw std::runtime_error(
          "failed to allocate command buffers from command pools");
    }
  }

  void WeRenderer::freeCommandBuffers() {
    vkFreeCommandBuffers(weDevice.device(), weDevice.getCommandPool(),
                         static_cast<uint32_t>(commandBuffers.size()),
                         commandBuffers.data());
    commandBuffers.clear();
  }

  VkCommandBuffer WeRenderer::beginFrame() {
    assert(!isFrameStarted && "cannot begin frame while frame is in progress");

    auto result = weSwapChain->acquireNextImage(&currentImageIndex);

    // surface is incompatible with swap chain; thus swap chain needs to be
    // recreated
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
      recreateSwapChain();
      return nullptr;
    }

    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
      throw std::runtime_error("failed to acquire the next swap chain image");
    }

    isFrameStarted = true;

    auto commandBuffer = getCurrentCommandBuffer();

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
      throw std::runtime_error("command buffer failed to begin recording");
    }
    return commandBuffer;
  }

  void WeRenderer::endFrame() {
    assert(isFrameStarted && "cannot end frame while frame is not in progress");
    auto commandBuffer = getCurrentCommandBuffer();
    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
      throw std::runtime_error("failed to record command buffer");
    }

    // submit command buffers to present swap chain image
    auto result =
        weSwapChain->submitCommandBuffers(&commandBuffer, &currentImageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR ||
        weWindow.wasWindowResized()) {
    // if the window was resized or the surface changed in some other way we need to recreate the swap chain
      weWindow.resetWindowResizedFlag();
      recreateSwapChain();
    }
    if (result != VK_SUCCESS) {
      throw std::runtime_error("failed to present swap chain image");
    }

    isFrameStarted = false;
    currentFrameIndex = (currentFrameIndex + 1) % WeSwapChain::MAX_FRAMES_IN_FLIGHT;
  }

  void WeRenderer::beginSwapChainRenderPass(VkCommandBuffer commandBuffer) {
    assert(isFrameStarted &&
           "cant begin swap chain render pass while no frame is in progress");
    assert(commandBuffer == getCurrentCommandBuffer() &&
           "cant begin render pass on command buffer from a different frame");

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = weSwapChain->getRenderPass();
    renderPassInfo.framebuffer = weSwapChain->getFrameBuffer(currentImageIndex);

    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = weSwapChain->getSwapChainExtent();

    std::array<VkClearValue, 2> clearValues{};
    clearValues[0].color = {{0.01f, 0.01f, 0.01f, 1.0f}};
    clearValues[1].depthStencil = {1.0f, 0};
    renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
    renderPassInfo.pClearValues = clearValues.data();

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo,
                         VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width =
        static_cast<float>(weSwapChain->getSwapChainExtent().width);
    viewport.height =
        static_cast<float>(weSwapChain->getSwapChainExtent().height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    VkRect2D scissor{{0, 0}, weSwapChain->getSwapChainExtent()};
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
  }

  void WeRenderer::endSwapChainRenderPass(VkCommandBuffer commandBuffer) {
    assert(isFrameStarted &&
           "cant end swap chain render pass while no frame is in progress");
    assert(commandBuffer == getCurrentCommandBuffer() &&
           "cant end render pass on command buffer from a different frame");

    vkCmdEndRenderPass(commandBuffer);
  }
} // namespace we
