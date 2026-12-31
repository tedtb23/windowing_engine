#ifndef FIRST_APP
#define FIRST_APP

#include "we_device.hpp"
#include "we_window.hpp"
#include "we_sim_object.hpp"
#include "we_renderer.hpp"
#include "we_descriptors.hpp"

#include <vulkan/vulkan_core.h>

namespace we {
class FirstApp {
public:
  static constexpr int WIDTH = 800;
  static constexpr int HEIGHT = 600;

  FirstApp();
  ~FirstApp();

  FirstApp(const FirstApp &) = delete;
  FirstApp &operator=(const FirstApp &) = delete;

  void run();

private:
  void loadSimObjects();

  WeWindow weWindow{WIDTH, HEIGHT, "First App"};
  WeDevice weDevice{weWindow};
  WeRenderer weRenderer{weWindow, weDevice};

  std::unique_ptr<WeDescriptorPool> globalPool{};
  WeSimObject::Map simObjects;
};
} // namespace we

#endif
