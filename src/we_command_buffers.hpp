#ifndef WE_COMMAND_BUFFERS
#define WE_COMMAND_BUFFERS

#include "we_device.hpp"

#include <vector>
#include <vulkan/vulkan_core.h>


namespace we {

class WeCommandBuffers {
public:
  explicit WeCommandBuffers(WeDevice& device);
  ~WeCommandBuffers();

  WeCommandBuffers(WeCommandBuffers &) = delete;
  WeCommandBuffers& operator=(WeCommandBuffers &) = delete;

  std::vector<VkCommandBuffer>& getCommandBuffers() { return commandBuffers; };
private:
  void createCommandBuffers();
  void freeCommandBuffers();

  WeDevice& weDevice;
  std::vector<VkCommandBuffer> commandBuffers;
};

} // namespace we

#endif
