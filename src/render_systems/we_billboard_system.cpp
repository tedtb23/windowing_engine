#include "we_billboard_system.hpp"
#include "we_pipeline.hpp"
#include <stdexcept>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>

#include <vulkan/vulkan_core.h>

namespace we {

struct BillboardPushConstants {
  glm::vec4 position{};
  glm::vec4 color{};
  float radius{0.0f};
};

WeBillboardSystem::WeBillboardSystem(WeDevice &device, VkRenderPass renderPass,
                                     VkDescriptorSetLayout globalSetLayout)
    : weDevice{device} {
  createPipelineLayout(globalSetLayout);
  createPipeline(renderPass);
}

WeBillboardSystem::~WeBillboardSystem() {
  vkDestroyPipelineLayout(weDevice.device(), pipelineLayout, nullptr);
}

void WeBillboardSystem::createPipelineLayout(
    VkDescriptorSetLayout globalSetLayout) {
  VkPushConstantRange pushConstantRange;
  pushConstantRange.stageFlags =
      VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
  pushConstantRange.offset = 0;
  pushConstantRange.size = sizeof(BillboardPushConstants);

  std::vector<VkDescriptorSetLayout> descriptorSetLayouts{globalSetLayout};

  VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
  pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  pipelineLayoutInfo.setLayoutCount =
      static_cast<uint32_t>(descriptorSetLayouts.size());
  pipelineLayoutInfo.pSetLayouts = descriptorSetLayouts.data();
  pipelineLayoutInfo.pushConstantRangeCount = 1;
  pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;

  if (vkCreatePipelineLayout(weDevice.device(), &pipelineLayoutInfo, nullptr,
                             &pipelineLayout) != VK_SUCCESS) {
    throw std::runtime_error("failed to create pipeline layout");
  }
}

void WeBillboardSystem::createPipeline(VkRenderPass renderPass) {
  assert(pipelineLayout != nullptr &&
         "cannot create pipeline before pipeline layout");

  PipelineConfigInfo pipelineConfig{};
  WePipeline::defaultPipelineConfigInfo(pipelineConfig);
  pipelineConfig.bindingDescriptions.clear();
  pipelineConfig.attributeDescriptions.clear();

  pipelineConfig.renderPass = renderPass;
  pipelineConfig.pipelineLayout = pipelineLayout;
  wePipeline = std::make_unique<WePipeline>(weDevice, pipelineConfig,
                                            "shaders/billboard.vert.spv",
                                            "shaders/billboard.frag.spv");
}

void WeBillboardSystem::update(WeFrameInfo &frameInfo, GlobalUbo &ubo) {
  int lightIndex = 0;
  for (auto &kv : frameInfo.simObjects) {
    auto &simObj = kv.second;
    if (simObj.pointLight == nullptr)
      continue;

    ubo.pointLights[lightIndex].position =
        glm::vec4{simObj.transform.translation, 0.f};
    ubo.pointLights[lightIndex].color =
        glm::vec4{simObj.color, simObj.pointLight->lightIntensity};
    lightIndex++;
  }
  ubo.numLights = lightIndex;
}

void WeBillboardSystem::render(WeFrameInfo &frameInfo) {
  wePipeline->bind(frameInfo.commandBuffer);

  vkCmdBindDescriptorSets(frameInfo.commandBuffer,
                          VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1,
                          &frameInfo.globalDescriptorSet, 0, nullptr);

  for (auto &kv : frameInfo.simObjects) {
    WeSimObject &simObj = kv.second;
    if (simObj.pointLight == nullptr)
      continue;

    BillboardPushConstants push{};
    push.position = glm::vec4{simObj.transform.translation, 0.f};
    push.color = glm::vec4{simObj.color, simObj.pointLight->lightIntensity};
    push.radius = simObj.transform.scale.x;

    vkCmdPushConstants(frameInfo.commandBuffer, pipelineLayout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                       sizeof(BillboardPushConstants), &push);

    vkCmdDraw(frameInfo.commandBuffer, 6, 1, 0, 0);
  }
}
} // namespace we
