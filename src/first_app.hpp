#ifndef FIRST_APP
#define FIRST_APP

#include "we_device.hpp"
#include "we_window.hpp"
#include "we_game_object.hpp"
#include "we_renderer.hpp"
#include "we_descriptors.hpp"

#include <vector>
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
  void loadGameObjects();

  WeWindow weWindow{WIDTH, HEIGHT, "First App"};
  WeDevice weDevice{weWindow};
  WeRenderer weRenderer{weWindow, weDevice};

  std::unique_ptr<WeDescriptorPool> globalPool{};
  std::vector<WeGameObject> gameObjects;
};
} // namespace we

#endif
