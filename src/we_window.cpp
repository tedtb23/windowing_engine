#include "we_window.hpp"

#include <iostream>
#include <stdexcept>

namespace we {

WeWindow::WeWindow(int w, int h, std::string name)
    : width{w}, height{h}, windowName{name} {
  initWindow();
}

WeWindow::~WeWindow() {
  glfwDestroyWindow(window);
  glfwTerminate();
}

void WeWindow::initWindow() {
  if (!glfwInit()) {
    std::cerr << "Failed to init GLFW\n";
    throw EXIT_FAILURE;
  }

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
  glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);
  glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);

  window =
      glfwCreateWindow(width, height, windowName.c_str(), nullptr, nullptr);

  if (window == nullptr) {
    std::cerr << "Failed to create GLFW window\n";
    glfwTerminate();
    throw EXIT_FAILURE;
  }

  glfwSetWindowUserPointer(window, this);
  glfwSetFramebufferSizeCallback(window, frameBufferResizeCallback);
}

void WeWindow::createWindowSurface(VkInstance instance, VkSurfaceKHR *surface) {
  if (glfwCreateWindowSurface(instance, window, nullptr, surface) !=
      VK_SUCCESS) {
    throw std::runtime_error("failed to create window surface");
  }
}


void WeWindow::frameBufferResizeCallback(GLFWwindow* window, int width, int height) {
  auto weWindow = reinterpret_cast<WeWindow*>(glfwGetWindowUserPointer(window));
  weWindow->frameBufferResized = true;
  weWindow->width = width;
  weWindow->height = height;
}

} // namespace we
