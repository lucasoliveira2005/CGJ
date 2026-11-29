#ifndef SCENENODE_HPP
#define SCENENODE_HPP

#include "../mgl/mgl.hpp"
#include <memory>
#include <vector>

struct PiecePose
{
  glm::vec3 position = glm::vec3(0.0f);
  glm::quat rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

  glm::mat4 toMatrix() const
  {
    return glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(rotation);
  }

  static PiecePose fromEuler(glm::vec3 pos, glm::vec3 eulerDegrees)
  {
    return {pos, glm::quat(glm::radians(eulerDegrees))};
  }
};

class SceneNode
{
public:
  mgl::Mesh *mesh = nullptr;
  mgl::ShaderProgram *shader = nullptr;
  glm::mat4 modelMatrix = glm::mat4(1.0f);
  glm::vec3 baseColor = glm::vec3(1.0f);
  std::vector<std::unique_ptr<SceneNode>> children;

  PiecePose boxConfiguration;
  PiecePose kangarooConfiguration;

  SceneNode(mgl::Mesh *m = nullptr, mgl::ShaderProgram *s = nullptr);
  virtual ~SceneNode() = default;

  void toggleConfiguration(bool iskangarooConfiguration);
  SceneNode *addChild(std::unique_ptr<SceneNode> child);
  void draw(const glm::mat4 &parentTransform = glm::mat4(1.0f)) const;
};

#endif