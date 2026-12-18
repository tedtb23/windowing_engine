#include "we_render_system.hpp"
#include "we_pipeline.hpp"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <vulkan/vulkan_core.h>

namespace we {

struct SimplePushConstantData {
  // push constants must be aligned to 2x-4x.. depending on scalar alignment
  glm::mat2 transform{1.f};
  glm::vec2 offset;
  alignas(16) glm::vec3 color;
};

WeRenderSystem::WeRenderSystem(WeDevice& device, VkRenderPass renderPass) : weDevice{device} {
  createPipelineLayout();
  createPipeline(renderPass);
}

WeRenderSystem::~WeRenderSystem() {
  vkDestroyPipelineLayout(weDevice.device(), pipelineLayout, nullptr);
}


void WeRenderSystem::createPipelineLayout() {
  VkPushConstantRange pushConstantRange;
  pushConstantRange.stageFlags =
      VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
  pushConstantRange.offset = 0;
  pushConstantRange.size = sizeof(SimplePushConstantData);

  VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
  pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  pipelineLayoutInfo.setLayoutCount = 0;
  pipelineLayoutInfo.pSetLayouts = nullptr;
  pipelineLayoutInfo.pushConstantRangeCount = 1;
  pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

  if (vkCreatePipelineLayout(weDevice.device(), &pipelineLayoutInfo, nullptr,
                             &pipelineLayout) != VK_SUCCESS) {
    throw std::runtime_error("failed to create pipeline layout");
  }
}

void WeRenderSystem::createPipeline(VkRenderPass renderPass) {
  assert(pipelineLayout != nullptr &&
         "cannot create pipeline before pipeline layout");

  PipelineConfigInfo pipelineConfig{};
  WePipeline::defaultPipelineConfigInfo(pipelineConfig);
  pipelineConfig.renderPass = renderPass;
  pipelineConfig.pipelineLayout = pipelineLayout;
  wePipeline = std::make_unique<WePipeline>(weDevice, pipelineConfig,
                                            "shaders/simple_shader.vert.spv",
                                            "shaders/simple_shader.frag.spv");
}

void WeRenderSystem::renderGameObjects(VkCommandBuffer commandBuffer, std::vector<WeGameObject>& gameObjects) {
  wePipeline->bind(commandBuffer);
  
  for (auto& obj : gameObjects) {
    obj.transform2D.rotation = glm::mod(obj.transform2D.rotation + 0.01f, glm::two_pi<float>()); // rotate the object

    SimplePushConstantData push;
    push.offset = obj.transform2D.translation;
    push.color = obj.color;
    push.transform = obj.transform2D.mat2();

    vkCmdPushConstants(commandBuffer, pipelineLayout,
                       VK_SHADER_STAGE_VERTEX_BIT |
                           VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(SimplePushConstantData), &push);
    obj.model->bind(commandBuffer);
    obj.model->draw(commandBuffer);
  }
}
} // namespace we
