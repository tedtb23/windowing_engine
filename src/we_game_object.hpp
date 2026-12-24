#ifndef WE_GAME_OBJECT
#define WE_GAME_OBJECT

#include "we_model.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include <memory>

namespace we {

struct TransformComponent {
  // 3d transform components
  glm::vec3 translation; // position offset
  glm::vec3 scale{1.f, 1.f, 1.f};
  glm::vec3 rotation{};

  // create a 4d affine transform matrix from scale, then rotZ, then rotX, then
  // rotY, then translation Matrix corrsponds to Translate * Ry * Rx * Rz *
  // Scale Rotations correspond to Tait-bryan angles of Y(1), X(2), Z(3)
  // https://en.wikipedia.org/wiki/Euler_angles#Rotation_matrix
  glm::mat4 mat4();

  glm::mat3 normalMatrix();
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
  TransformComponent transform{};

private:
  WeGameObject(id_t objId) : id{objId} {}

  id_t id;
};
} // namespace we

#endif
