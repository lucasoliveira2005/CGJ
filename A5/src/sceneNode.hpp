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
private:
  float animT = 1.0f;
  static constexpr float ANIM_SPEED = 0.8f;
  
public:
  bool active = true;
  std::vector<std::unique_ptr<SceneNode>> children;
  mgl::Mesh *mesh = nullptr;
  mgl::ShaderProgram *shader = nullptr;

  glm::mat4 modelMatrix = glm::mat4(1.0f);
  glm::mat4 transformMatrix = glm::mat4(1.0f);
  glm::vec3 baseColor = glm::vec3(1.0f);

  PiecePose boxConfiguration;
  PiecePose kangarooConfiguration;

  bool isTransparent = false;
  bool cullBackFaces = false;
  bool additiveBlend = false;
  
  int animationDirection = 0;
  float shininess = 32.0f;
  float refractiveIndex  = 1.50f;
  float baseReflectivity = 0.04f;
  float alpha          = 1.00f;

  // DEBUG
  bool wireframeMode = false;

  SceneNode(mgl::Mesh *m = nullptr, mgl::ShaderProgram *s = nullptr);
  virtual ~SceneNode() = default;

  void toggleConfiguration(bool iskangarooConfiguration);
  SceneNode *addChild(std::unique_ptr<SceneNode> child);
  void setAnimationDirection(int dir);
  void updateAnimation(float elapsed);
  void draw(const glm::mat4 &parentTransform = glm::mat4(1.0f)) const;
};

#endif
