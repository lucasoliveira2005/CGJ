#ifndef SCENENODE_HPP
#define SCENENODE_HPP

#include "../mgl/mgl.hpp"
#include <memory>
#include <vector>

class SceneNode {
public:
  mgl::Mesh *mesh = nullptr;
  mgl::ShaderProgram *shader = nullptr;
  glm::mat4 modelMatrix = glm::mat4(1.0f);
  glm::vec3 baseColor = glm::vec3(1.0f);
  std::vector<std::unique_ptr<SceneNode>> children;

  SceneNode(mgl::Mesh *m = nullptr, mgl::ShaderProgram *s = nullptr);
  virtual ~SceneNode() = default;

  SceneNode *addChild(std::unique_ptr<SceneNode> child);
  void draw(const glm::mat4 &parentTransform = glm::mat4(1.0f)) const;
};

#endif