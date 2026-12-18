#ifndef WE_MODEL
#define WE_MODEL

#include "we_device.hpp"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include <vector>

namespace we {
class WeModel {
public:

  struct Vertex {
    glm::vec2 position;
    glm::vec3 color;

    static std::vector<VkVertexInputBindingDescription> getBindingDescriptions();
    static std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
  };

  WeModel(WeDevice &device, const std::vector<Vertex> &vertices);
  ~WeModel();

  WeModel(const WeModel &) = delete;
  WeModel &operator=(const WeModel &) = delete;

  void bind(VkCommandBuffer commandBuffer);
  void draw(VkCommandBuffer commandBuffer);
private:
  void createVertexBuffers(const std::vector<Vertex> &vertices);

  WeDevice &weDevice;
  VkBuffer vertexBuffer;
  VkDeviceMemory vertexBufferMemory;
  uint32_t vertexCount;
};
} // namespace we

#endif
