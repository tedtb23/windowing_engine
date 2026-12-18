#ifndef WE_GAME_OBJECT
#define WE_GAME_OBJECT

#include "we_model.hpp"

#include <memory>

namespace we {

struct Transform2DComponent {
  // 2d transform components
  glm::vec2 translation;
  glm::vec2 scale{1.f, 1.f};
  float rotation = 0.f;

  // create a 2d transform from components
  glm::mat2 mat2() {
    const float s = glm::sin(rotation);
    const float c = glm::cos(rotation);
    glm::mat2 rotMatrix{{c, s}, {-s, c}};

    glm::mat2 scaleMatrix{{scale.x, .0f}, {.0f, scale.y}}; 
    return rotMatrix * scaleMatrix;
  };
};

class WeGameObject {
public:
  using id_t = unsigned int;

  static WeGameObject createGameObject() {
    static id_t currentId = 0;

    return WeGameObject{currentId++};
  }

  // disable copy constructors, enable move constructors
  WeGameObject(const WeGameObject &) = delete;
  WeGameObject &operator=(const WeGameObject &) = delete;
  WeGameObject(WeGameObject &&) = default;
  WeGameObject &operator=(WeGameObject &&) = default;

  id_t getId() { return id; };

  std::shared_ptr<WeModel> model{};
  glm::vec3 color{};
  Transform2DComponent transform2D{};
private:
  WeGameObject(id_t objId): id{objId} {}

  id_t id;
};
} // namespace we

#endif
