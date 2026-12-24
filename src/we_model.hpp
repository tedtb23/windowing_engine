#ifndef WE_MODEL
#define WE_MODEL

#include "we_device.hpp"
#include "we_buffer.hpp"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include <memory>
#include <vector>

namespace we {
class WeModel {
public:

  struct Vertex {
    glm::vec3 position{};
    glm::vec3 color{};
    glm::vec3 normal{};
    glm::vec2 uv{};

    bool operator==(const Vertex& other) const {
      return position == other.position && color == other.color && normal == other.normal && uv == other.uv;
    } 

    static std::vector<VkVertexInputBindingDescription> getBindingDescriptions();
    static std::vector<VkVertexInputAttributeDescription> getAttributeDescriptions();
  };

  struct Builder {
    std::vector<Vertex> vertices{};
    std::vector<uint32_t> indices{};

    void loadModels(const std::string& filePath);
  };

  WeModel(WeDevice& device, const Builder& vertices);
  ~WeModel();

  WeModel(const WeModel &) = delete;
  WeModel &operator=(const WeModel &) = delete;

  static std::unique_ptr<WeModel> createModelFromFile(WeDevice& device, const std::string& filePath);

   uint32_t getVertexCount() const { return vertexCount; };
   uint32_t getIndexCount() const { return indexCount; };

  void bind(VkCommandBuffer commandBuffer);
  void draw(VkCommandBuffer commandBuffer);
private:
  void createVertexBuffers(const std::vector<Vertex> &vertices);
  void createIndexBuffers(const std::vector<uint32_t> &indices);

  WeDevice &weDevice;
  std::unique_ptr<WeBuffer> vertexBuffer;
  uint32_t vertexCount;

  bool hasIndexBuffer{false};
  std::unique_ptr<WeBuffer> indexBuffer;
  uint32_t indexCount;
};
} // namespace we

#endif
