#include "sceneNode.hpp"

SceneNode::SceneNode(mgl::Mesh *m, mgl::ShaderProgram *s)
    : mesh(m), shader(s) {}

void SceneNode::toggleConfiguration(bool iskangarooConfiguration)
{
  if (iskangarooConfiguration)
  {
    modelMatrix = kangarooConfiguration.toMatrix();
  }
  else
  {
    modelMatrix = boxConfiguration.toMatrix();
  }

  for (const auto &child : children)
  {
    child->toggleConfiguration(iskangarooConfiguration);
  }
}

SceneNode *SceneNode::addChild(std::unique_ptr<SceneNode> child)
{
  SceneNode *ptr = child.get();
  children.push_back(std::move(child));
  return ptr;
}

void SceneNode::draw(const glm::mat4 &parentTransform) const
{
  glm::mat4 worldMatrix = parentTransform * modelMatrix;

  if (mesh != nullptr && shader != nullptr)
  {
    shader->bind();

    GLint modelMatrixId = shader->Uniforms[mgl::MODEL_MATRIX].index;
    glUniformMatrix4fv(modelMatrixId, 1, GL_FALSE, glm::value_ptr(worldMatrix));

    GLint baseColorId = shader->Uniforms["baseColor"].index;
    glUniform3fv(baseColorId, 1, glm::value_ptr(baseColor));

    mesh->draw();
    shader->unbind();
  }

  for (const auto &child : children)
  {
    child->draw(worldMatrix);
  }
}