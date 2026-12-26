#include "first_app.hpp"
#include "keyboard_movement_controller.hpp"
#include "we_buffer.hpp"
#include "we_camera.hpp"
#include "we_game_object.hpp"
#include "we_render_system.hpp"
#include "we_swap_chain.hpp"

#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <vulkan/vulkan_core.h>

#include <chrono>

namespace we {

struct GlobalUbo {
  glm::mat4 projectionView{1.f};
  glm::vec3 lightDirection = glm::normalize(glm::vec3{1.f, -3.f, -1.f});
};

// general steps:
// 0. start render system with swap chain's render pass
// 1. begin the frame and ensure the returned commandBuffer is not nullptr
// 2. begin the render pass with the command buffer
// 3. render and display any objects using the command buffer
// 4. end the render pass with the command buffer
// 5. end the frame
// 6. idle?
void FirstApp::run() {
  std::vector<std::unique_ptr<WeBuffer>> uboBuffers(
      WeSwapChain::MAX_FRAMES_IN_FLIGHT);
  for (int i = 0; static_cast<size_t>(i) < uboBuffers.size(); i++) {
    uboBuffers[i] = std::make_unique<WeBuffer>(
        weDevice, sizeof(GlobalUbo), 1, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
        weDevice.properties.limits.minUniformBufferOffsetAlignment);
    uboBuffers[i]->map();
  };

  auto globalSetLayout = WeDescriptorSetLayout::Builder(weDevice).addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT).build();

  std::vector<VkDescriptorSet> globalDescriptorSets(WeSwapChain::MAX_FRAMES_IN_FLIGHT);
  for (int i = 0; static_cast<size_t>(i) < globalDescriptorSets.size(); i++) {
    auto bufferInfo = uboBuffers[i]->descriptorInfo();
    WeDescriptorWriter(*globalSetLayout, *globalPool).writeBuffer(0, &bufferInfo).build(globalDescriptorSets[i]);
  }

  WeRenderSystem renderSystem{weDevice, weRenderer.getSwapChainRenderPass(), globalSetLayout->getDescriptorSetLayout()};

  WeCamera camera{};
  camera.setViewTarget(glm::vec3{-1.f, -2.f, 2.f}, glm::vec3{0.f, 0.f, 2.5f});

  auto viewerObject = WeGameObject::createGameObject();
  KeyboardMovementController cameraController{};
  auto currentTime = std::chrono::high_resolution_clock::now();

  while (!weWindow.shouldClose()) {
    glfwPollEvents();

    auto newTime = std::chrono::high_resolution_clock::now(); // after blocking
    float frameTime =
        std::chrono::duration<float, std::chrono::seconds::period>(newTime -
                                                                   currentTime)
            .count();
    currentTime = newTime;

    cameraController.moveInPlaneXZ(weWindow.getGLFWwindow(), frameTime,
                                   viewerObject);
    camera.setViewYXZ(viewerObject.transform.translation,
                      viewerObject.transform.rotation);
    float aspect = weRenderer.getAspectRatio();
    camera.setPerspectiveProjection(glm::radians(90.f), aspect, 0.1f, 10.f);

    if (auto commandBuffer = weRenderer.beginFrame()) {
      // update
      int frameIndex = weRenderer.getFrameIndex();
      WeFrameInfo frameInfo{frameIndex, frameTime, commandBuffer, camera, globalDescriptorSets[frameIndex]};

      // write buffer updates to gpu
      GlobalUbo ubo{};
      ubo.projectionView = camera.getProjection() * camera.getView();
      uboBuffers[frameIndex]->writeToBuffer(&ubo);
      uboBuffers[frameIndex]->flush();

      // render
      weRenderer.beginSwapChainRenderPass(commandBuffer);
      renderSystem.renderGameObjects(frameInfo, gameObjects);
      weRenderer.endSwapChainRenderPass(commandBuffer);
      weRenderer.endFrame();
    }
  }

  vkDeviceWaitIdle(weDevice.device());
};

FirstApp::FirstApp() {
  globalPool = WeDescriptorPool::Builder(weDevice)
                   .setMaxSets(WeSwapChain::MAX_FRAMES_IN_FLIGHT)
                   .addPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                WeSwapChain::MAX_FRAMES_IN_FLIGHT)
                   .build();
  loadGameObjects();
}

FirstApp::~FirstApp() {}

void FirstApp::loadGameObjects() {
  std::unique_ptr<WeModel> objectModel =
      WeModel::createModelFromFile(weDevice, "models/flat_vase.obj");
  std::unique_ptr<WeModel> objectModel2 =
      WeModel::createModelFromFile(weDevice, "models/smooth_vase.obj");

  std::printf("Vertex count: %u\n", objectModel->getVertexCount());
  std::printf("Index count: %u\n", objectModel->getIndexCount());
  std::printf("Vertex count: %u\n", objectModel2->getVertexCount());
  std::printf("Index count: %u\n", objectModel2->getIndexCount());

  auto gObj1 = WeGameObject::createGameObject();
  auto gObj2 = WeGameObject::createGameObject();
  gObj1.model = std::move(objectModel);
  gObj1.transform.translation = {.0f, .0f, 2.5f};
  gObj1.transform.scale = {2.f, 0.5f, 2.f};
  gameObjects.push_back(std::move(gObj1));
  gObj2.model = std::move(objectModel2);
  gObj2.transform.translation = {1.f, .0f, 2.5f};
  gObj2.transform.scale = {2.f, 2.f, 2.f};
  gameObjects.push_back(std::move(gObj2));
}
} // namespace we
