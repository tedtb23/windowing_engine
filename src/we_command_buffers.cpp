#include "we_command_buffers.hpp"
#include "we_swap_chain.hpp"

namespace we {

WeCommandBuffers::WeCommandBuffers(WeDevice& device) : weDevice{device} {
  createCommandBuffers();
}

WeCommandBuffers::~WeCommandBuffers() {
  freeCommandBuffers();
}

void WeCommandBuffers::createCommandBuffers() {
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

  void WeCommandBuffers::freeCommandBuffers() {
    vkFreeCommandBuffers(weDevice.device(), weDevice.getCommandPool(),
                         static_cast<uint32_t>(commandBuffers.size()),
                         commandBuffers.data());
    commandBuffers.clear();
  }

} // namespace we
