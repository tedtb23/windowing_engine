#include "we_model.hpp"
#include "we_utils.hpp"
#include <stdexcept>

#ifndef TOBJ_ENABLE_FILE_IO
#define TOBJ_ENABLE_FILE_IO
#endif
#include <tiny_obj_c.h>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>

#include <cassert>
#include <cstring>
#include <unordered_map>
#include <vulkan/vulkan_core.h>

namespace std {
template <> struct hash<we::WeModel::Vertex> {
  size_t operator()(we::WeModel::Vertex const &vertex) const {
    size_t seed = 0;
    we::hashCombine(seed, vertex.position, vertex.color, vertex.normal,
                    vertex.uv);
    return seed;
  }
};
} // namespace std

namespace we {
WeModel::WeModel(WeDevice &device, const WeModel::Builder &builder)
    : weDevice{device} {
  createVertexBuffers(builder.vertices);
  createIndexBuffers(builder.indices);
}
WeModel::~WeModel() {
}

void WeModel::createVertexBuffers(
    const std::vector<WeModel::Vertex> &vertices) {
  vertexCount = static_cast<uint32_t>(vertices.size());
  assert(vertexCount >= 3 && "vertex count must be at least 3");

  VkDeviceSize bufferSize = sizeof(vertices[0]) * vertexCount;
  uint32_t vertexSize = sizeof(vertices[0]);

  WeBuffer stagingBuffer{weDevice, vertexSize, vertexCount, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};

  stagingBuffer.map();
  stagingBuffer.writeToBuffer((void*) vertices.data());
  stagingBuffer.unmap();

  vertexBuffer = std::make_unique<WeBuffer>(
      weDevice, vertexSize, vertexCount,
      VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

  weDevice.copyBuffer(stagingBuffer.getBuffer(), vertexBuffer->getBuffer(), bufferSize);
}

void WeModel::createIndexBuffers(const std::vector<uint32_t> &indices) {
  indexCount = static_cast<uint32_t>(indices.size());
  hasIndexBuffer = indexCount > 0;

  if (!hasIndexBuffer)
    return;

  VkDeviceSize bufferSize = sizeof(indices[0]) * indexCount;

  WeBuffer stagingBuffer{weDevice, sizeof(uint32_t), indexCount, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
  stagingBuffer.map();
  stagingBuffer.writeToBuffer((void*)indices.data());
  stagingBuffer.unmap();

  indexBuffer = std::make_unique<WeBuffer>(
      weDevice , sizeof(uint32_t), indexCount,
      VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

  weDevice.copyBuffer(stagingBuffer.getBuffer(), indexBuffer->getBuffer(), bufferSize);
}

std::unique_ptr<WeModel>
WeModel::createModelFromFile(WeDevice &device, const std::string &filePath) {
  Builder builder{};
  builder.loadModels(filePath);

  return std::make_unique<WeModel>(device, builder);
}

void WeModel::bind(VkCommandBuffer commandBuffer) {
  VkBuffer buffers[] = {vertexBuffer->getBuffer()};
  VkDeviceSize offsets[] = {0};
  vkCmdBindVertexBuffers(commandBuffer, 0, 1, buffers, offsets);

  if (hasIndexBuffer) {
    vkCmdBindIndexBuffer(commandBuffer, indexBuffer->getBuffer(), 0, VK_INDEX_TYPE_UINT32);
  }
}

void WeModel::draw(VkCommandBuffer commandBuffer) {
  if (hasIndexBuffer) {
    vkCmdDrawIndexed(commandBuffer, indexCount, 1, 0, 0, 0);
  } else {
    vkCmdDraw(commandBuffer, vertexCount, 1, 0, 0);
  }
}

std::vector<VkVertexInputBindingDescription>
WeModel::Vertex::getBindingDescriptions() {
  std::vector<VkVertexInputBindingDescription> bindingDescriptions(1);
  bindingDescriptions[0].binding = 0;
  bindingDescriptions[0].stride = sizeof(Vertex);
  bindingDescriptions[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
  return bindingDescriptions;
}

std::vector<VkVertexInputAttributeDescription>
WeModel::Vertex::getAttributeDescriptions() {
  std::vector<VkVertexInputAttributeDescription> attributeDescriptions{};
  // location, binding, format, offset
  attributeDescriptions.push_back({0, 0,  VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position)});
  attributeDescriptions.push_back({1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, color)});
  attributeDescriptions.push_back({2, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)});
  attributeDescriptions.push_back({3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, uv)});
  
  return attributeDescriptions;
}

void WeModel::Builder::loadModels(const std::string &filePath) {
  tobj_scene_f scene;
  tobj_load_config cfg = tobj_default_config(); // triangulate = true
  tobj_diag diag{};

  if (tobj_load_obj_from_file(&scene, filePath.c_str(), &cfg, &diag) !=
      TOBJ_OK) {
    if (diag.err) {
      tobj_scene_free_f(&scene);
      tobj_diag_free(&diag, NULL);
      throw std::runtime_error(diag.err);
    }
  }

  vertices.clear();
  indices.clear();

  std::unordered_map<Vertex, uint32_t> uniqueVertices;
  for (size_t s = 0; s < scene.num_shapes; s++) {
    const tobj_mesh_f *mesh = &scene.shapes[s].mesh;
    for (size_t i = 0; i < mesh->num_indices; i++) {
      tobj_index idx = mesh->indices[i];
      float x = scene.attrib.vertices.ptr[3 * idx.vertex_index + 0];
      float y = scene.attrib.vertices.ptr[3 * idx.vertex_index + 1];
      float z = scene.attrib.vertices.ptr[3 * idx.vertex_index + 2];

      float r = 0, g = 0, b = 0;
      if (static_cast<size_t>(3 * idx.vertex_index + 2) <
          scene.attrib.colors.count) {
        r = scene.attrib.colors.ptr[3 * idx.vertex_index + 0];
        g = scene.attrib.colors.ptr[3 * idx.vertex_index + 1];
        b = scene.attrib.colors.ptr[3 * idx.vertex_index + 2];
      }

      float n1 = 0, n2 = 0, n3 = 0, u = 0, v = 0;
      if (static_cast<size_t>(3 * idx.normal_index + 2) <
          scene.attrib.normals.count) {
        n1 = scene.attrib.normals.ptr[3 * idx.normal_index + 0];
        n2 = scene.attrib.normals.ptr[3 * idx.normal_index + 1];
        n3 = scene.attrib.normals.ptr[3 * idx.normal_index + 2];
      }
      if (static_cast<size_t>(3 * idx.texcoord_index + 1) <
          scene.attrib.texcoords.count) {
        u = scene.attrib.texcoords.ptr[idx.texcoord_index];
        v = scene.attrib.texcoords.ptr[idx.texcoord_index + 1];
      }

      Vertex vertex{glm::vec3{x, y, z}, glm::vec3{r, g, b},
                    glm::vec3{n1, n2, n3}, glm::vec2{u, v}};

      if (!uniqueVertices.contains(vertex)) {
        std::size_t vertexIndex = vertices.size();
        indices.push_back(vertexIndex);
        uniqueVertices.insert(std::pair{vertex, vertexIndex});
        vertices.push_back(vertex);
      } else {
        indices.push_back(uniqueVertices.find(vertex)->second);
      }
    }
  }

  tobj_scene_free_f(&scene);
  tobj_diag_free(&diag, NULL);
}
} // namespace we
