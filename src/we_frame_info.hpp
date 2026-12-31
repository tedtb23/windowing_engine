#ifndef WE_FRAME_INFO
#define WE_FRAME_INFO

#include "we_camera.hpp"
#include "we_sim_object.hpp"
#include <vulkan/vulkan_core.h>

namespace we {

#define MAX_LIGHTS 10

struct PointLight {
  glm::vec4 position; // ignore w
  glm::vec4 color; // w is intensity
};

struct GlobalUbo {
  glm::mat4 projectionMatrix{1.f};
  glm::mat4 viewMatrix{1.f};

  glm::vec4 ambientLightColor{1.f, 1.f, 1.f, 0.02f}; // w is light intensity
  PointLight pointLights[MAX_LIGHTS];
  int numLights{0};
};

struct WeFrameInfo {
  int frameIndex;
  float frameTime;
  VkCommandBuffer commandBuffer;
  WeCamera &camera;
  VkDescriptorSet globalDescriptorSet;
  WeSimObject::Map &simObjects;
};

} // namespace we

#endif
