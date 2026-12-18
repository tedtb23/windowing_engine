#include "first_app.hpp"
#include "we_game_object.hpp"
#include "we_render_system.hpp"

#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <vulkan/vulkan_core.h>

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
  WeRenderSystem renderSystem{weDevice, weRenderer.getSwapChainRenderPass()};

  while (!weWindow.shouldClose()) {
    glfwPollEvents();
    if (auto commandBuffer = weRenderer.beginFrame()) {
      weRenderer.beginSwapChainRenderPass(commandBuffer);
      renderSystem.renderGameObjects(commandBuffer, gameObjects);
      weRenderer.endSwapChainRenderPass(commandBuffer);
      weRenderer.endFrame();
    }
  }

  vkDeviceWaitIdle(weDevice.device());
};

FirstApp::FirstApp() { loadGameObjects(); }

FirstApp::~FirstApp() {}

void FirstApp::loadGameObjects() {
  std::vector<WeModel::Vertex> vertices{{{0.0f, -0.5f}, {1.0f, 0.0f, 0.0f}},
                                        {{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},
                                        {{-0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}}};

  auto weModel = std::make_shared<WeModel>(weDevice, vertices);

  auto triangle = WeGameObject::createGameObject();
  triangle.model = weModel;
  triangle.color = {0.1f, 0.8f, 0.1f};
  triangle.transform2D.translation.x = 0.2f;
  triangle.transform2D.scale = {2.f, .5f};
  triangle.transform2D.rotation =
      0.25f * glm::two_pi<float>(); // quarter of 2pi is 90 degrees

  gameObjects.push_back(std::move(triangle));
}
} // namespace we
