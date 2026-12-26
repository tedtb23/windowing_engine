#ifndef WE_DESCRIPTORS
#define WE_DESCRIPTORS

#include "we_device.hpp"

// std
#include <memory>
#include <unordered_map>
#include <vector>

namespace we {

class WeDescriptorSetLayout {
 public:
  class Builder {
   public:
    Builder(WeDevice &weDevice) : weDevice{weDevice} {}

    Builder &addBinding(
        uint32_t binding,
        VkDescriptorType descriptorType,
        VkShaderStageFlags stageFlags,
        uint32_t count = 1);
    std::unique_ptr<WeDescriptorSetLayout> build() const;

   private:
    WeDevice &weDevice;
    std::unordered_map<uint32_t, VkDescriptorSetLayoutBinding> bindings{};
  };

  WeDescriptorSetLayout(
      WeDevice &weDevice, const std::unordered_map<uint32_t, VkDescriptorSetLayoutBinding>& bindings);
  ~WeDescriptorSetLayout();
  WeDescriptorSetLayout(const WeDescriptorSetLayout &) = delete;
  WeDescriptorSetLayout &operator=(const WeDescriptorSetLayout &) = delete;

  VkDescriptorSetLayout getDescriptorSetLayout() const { return descriptorSetLayout; }

 private:
  WeDevice &weDevice;
  VkDescriptorSetLayout descriptorSetLayout;
  std::unordered_map<uint32_t, VkDescriptorSetLayoutBinding> bindings;

  friend class WeDescriptorWriter;
};

class WeDescriptorPool {
 public:
  class Builder {
   public:
    explicit Builder(WeDevice &weDevice) : weDevice{weDevice} {}

    Builder &addPoolSize(VkDescriptorType descriptorType, uint32_t count);
    Builder &setPoolFlags(VkDescriptorPoolCreateFlags flags);
    Builder &setMaxSets(uint32_t count);
    std::unique_ptr<WeDescriptorPool> build() const;

   private:
    WeDevice &weDevice;
    std::vector<VkDescriptorPoolSize> poolSizes{};
    uint32_t maxSets = 1000;
    VkDescriptorPoolCreateFlags poolFlags = 0;
  };

  WeDescriptorPool(
      WeDevice &weDevice,
      uint32_t maxSets,
      VkDescriptorPoolCreateFlags poolFlags,
      const std::vector<VkDescriptorPoolSize> &poolSizes);
  ~WeDescriptorPool();
  WeDescriptorPool(const WeDescriptorPool &) = delete;
  WeDescriptorPool &operator=(const WeDescriptorPool &) = delete;

  bool allocateDescriptorSet(
      const VkDescriptorSetLayout descriptorSetLayout, VkDescriptorSet &descriptor) const;

  void freeDescriptors(std::vector<VkDescriptorSet> &descriptors) const;

  void resetPool();

 private:
  WeDevice &weDevice;
  VkDescriptorPool descriptorPool;

  friend class WeDescriptorWriter;
};

class WeDescriptorWriter {
 public:
  WeDescriptorWriter(WeDescriptorSetLayout &setLayout, WeDescriptorPool &pool);

  WeDescriptorWriter &writeBuffer(uint32_t binding, VkDescriptorBufferInfo *bufferInfo);
  WeDescriptorWriter &writeImage(uint32_t binding, VkDescriptorImageInfo *imageInfo);

  bool build(VkDescriptorSet &set);
  void overwrite(VkDescriptorSet &set);

 private:
  WeDescriptorSetLayout &setLayout;
  WeDescriptorPool &pool;
  std::vector<VkWriteDescriptorSet> writes;
};

}  // namespace we


#endif
