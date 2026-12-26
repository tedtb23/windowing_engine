#ifndef WE_WINDOW
#define WE_WINDOW

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <string>

namespace we {
class WeWindow {

public:
  WeWindow(int w, int h, std::string windowName);
  ~WeWindow();

  bool shouldClose() { return glfwWindowShouldClose(window); };
  void createWindowSurface(VkInstance instance, VkSurfaceKHR *surface);
  VkExtent2D getExtent() {
    return {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
  };
  bool wasWindowResized() { return frameBufferResized; };
  void resetWindowResizedFlag() { frameBufferResized = false; };
  GLFWwindow* getGLFWwindow() const { return window; };
  const std::string& getWindowName() const { return windowName; };

private:
  static void frameBufferResizeCallback(GLFWwindow* window, int width, int height);
  void initWindow();

  GLFWwindow *window;
  std::string windowName;

  int width;
  int height;
  bool frameBufferResized;
};
} // namespace we
#endif // WE_WINDOW
