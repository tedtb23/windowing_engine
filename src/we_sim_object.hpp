#ifndef WE_GAME_OBJECT
#define WE_GAME_OBJECT

#include "we_model.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include <memory>
#include <unordered_map>

namespace we {

struct PointLightComponent {
  float lightIntensity = 1.0f;
};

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

class WeSimObject {
public:
  using id_t = unsigned int;
  using Map = std::unordered_map<id_t, WeSimObject>;

  static WeSimObject createSimObject() {
    static id_t currentId = 0;

    return WeSimObject{currentId++};
  }

  static WeSimObject createPointLight(float intensity = 10.0f, float radius = 0.1f, glm::vec3 color = glm::vec3(1.f));

  // disable copy constructors, enable move constructors
  WeSimObject(const WeSimObject &) = delete;
  WeSimObject &operator=(const WeSimObject &) = delete;
  WeSimObject(WeSimObject &&) = default;
  WeSimObject &operator=(WeSimObject &&) = default;

  id_t getId() { return id; };

  // optional pointer components
  std::shared_ptr<WeModel> model{};
  std::unique_ptr<PointLightComponent> pointLight = nullptr;

  glm::vec3 color{};
  TransformComponent transform{};

private:
  WeSimObject(id_t objId) : id{objId} {}

  id_t id;
};
} // namespace we

#endif
