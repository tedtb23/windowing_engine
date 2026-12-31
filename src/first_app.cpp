#include "first_app.hpp"
#include "keyboard_movement_controller.hpp"
#include "render_systems/we_3d_system.hpp"
#include "render_systems/we_billboard_system.hpp"
#include "we_buffer.hpp"
#include "we_camera.hpp"
#include "we_sim_object.hpp"
#include "we_swap_chain.hpp"

#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <vulkan/vulkan_core.h>

#include <chrono>

namespace we {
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

  auto globalSetLayout = WeDescriptorSetLayout::Builder(weDevice)
                             .addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                         VK_SHADER_STAGE_ALL_GRAPHICS)
                             .build();

  std::vector<VkDescriptorSet> globalDescriptorSets(
      WeSwapChain::MAX_FRAMES_IN_FLIGHT);
  for (int i = 0; static_cast<size_t>(i) < globalDescriptorSets.size(); i++) {
    auto bufferInfo = uboBuffers[i]->descriptorInfo();
    WeDescriptorWriter(*globalSetLayout, *globalPool)
        .writeBuffer(0, &bufferInfo)
        .build(globalDescriptorSets[i]);
  }

  WeBillboardSystem billboardSystem{weDevice,
                                    weRenderer.getSwapChainRenderPass(),
                                    globalSetLayout->getDescriptorSetLayout()};
  We3dSystem renderSystem{weDevice, weRenderer.getSwapChainRenderPass(),
                          globalSetLayout->getDescriptorSetLayout()};

  WeCamera camera{};
  camera.setViewTarget(glm::vec3{-1.f, -2.f, 2.f}, glm::vec3{0.f, 0.f, 2.5f});

  auto viewerObject = WeSimObject::createSimObject();
  viewerObject.transform.translation.z = -2.5f;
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
      int frameIndex = weRenderer.getFrameIndex();
      WeFrameInfo frameInfo{frameIndex,
                            frameTime,
                            commandBuffer,
                            camera,
                            globalDescriptorSets[frameIndex],
                            simObjects};

      // update
      GlobalUbo ubo{};
      ubo.projectionMatrix = camera.getProjection();
      ubo.viewMatrix = camera.getView();
      billboardSystem.update(frameInfo, ubo);
      // write buffer updates to gpu
      uboBuffers[frameIndex]->writeToBuffer(&ubo);
      uboBuffers[frameIndex]->flush();

      // render
      weRenderer.beginSwapChainRenderPass(commandBuffer);

      renderSystem.renderSimObjects(frameInfo);
      billboardSystem.render(frameInfo);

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
  loadSimObjects();
}

FirstApp::~FirstApp() {}

void FirstApp::loadSimObjects() {
  std::unique_ptr<WeModel> objectModel =
      WeModel::createModelFromFile(weDevice, "models/flat_vase.obj");
  std::unique_ptr<WeModel> objectModel2 =
      WeModel::createModelFromFile(weDevice, "models/smooth_vase.obj");
  std::unique_ptr<WeModel> floorModel =
      WeModel::createModelFromFile(weDevice, "models/quad.obj");

  std::printf("Vertex count: %u\n", objectModel->getVertexCount());
  std::printf("Index count: %u\n", objectModel->getIndexCount());
  std::printf("Vertex count: %u\n", objectModel2->getVertexCount());
  std::printf("Index count: %u\n", objectModel2->getIndexCount());

  auto obj1 = WeSimObject::createSimObject();
  auto obj2 = WeSimObject::createSimObject();
  auto floor = WeSimObject::createSimObject();

  floor.model = std::move(floorModel);
  floor.transform.translation = {0.f, .5f, 0.f};
  floor.transform.scale = {3.f, 1.f, 3.f};
  simObjects.emplace(floor.getId(), std::move(floor));

  obj1.model = std::move(objectModel);
  obj1.transform.translation = {.0f, .0f, .0f};
  obj1.transform.scale = {2.f, 0.5f, 2.f};
  simObjects.emplace(obj1.getId(), std::move(obj1));

  obj2.model = std::move(objectModel2);
  obj2.transform.translation = {1.f, .0f, .0f};
  obj2.transform.scale = {2.f, 2.f, 2.f};
  simObjects.emplace(obj2.getId(), std::move(obj2));

  std::vector<glm::vec3> lightColors{
      {1.f, .1f, .1f}, {.1f, .1f, 1.f}, {.1f, 1.f, .1f},
      {1.f, 1.f, .1f}, {.1f, 1.f, 1.f}, {1.f, 1.f, 1.f},
  };

  for (int i = 0; static_cast<size_t>(i) < lightColors.size(); i++) {
    auto pointLight = WeSimObject::createPointLight(0.2f);
    pointLight.color = lightColors[i];
    auto rotateLight = glm::rotate(
        glm::mat4(1.f), (i * glm::two_pi<float>()) / lightColors.size(),
        {0.f, -1.f, 0.f});
    pointLight.transform.translation =
        glm::vec3(rotateLight * glm::vec4{-1.f, -1.f, -1.f, 1.f});
    simObjects.emplace(pointLight.getId(), std::move(pointLight));
  }
}
} // namespace we
