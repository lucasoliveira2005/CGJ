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

void SceneNode::setAnimationDirection(int dir)
{
  animationDirection = dir;
  for (const auto &child : children)
  {
    child->setAnimationDirection(dir);
  }
}

void SceneNode::updateAnimation(float elapsed)
{
  if (animationDirection != 0)
  {
    animT = glm::clamp(animT + animationDirection * ANIM_SPEED * elapsed, 0.0f, 1.0f);

    if (mesh != nullptr)
    {
      PiecePose currentPose;
      currentPose.position = glm::mix(boxConfiguration.position, kangarooConfiguration.position, animT);
      currentPose.rotation = glm::slerp(boxConfiguration.rotation, kangarooConfiguration.rotation, animT);

      modelMatrix = currentPose.toMatrix();
    }
  }

  for (const auto &child : children)
  {
    child->updateAnimation(elapsed);
  }
}

void SceneNode::draw(const glm::mat4 &parentTransform) const
{
  glm::mat4 nodeTransform = parentTransform * modelMatrix;
  glm::mat4 worldMatrix = nodeTransform * transformMatrix;

  if (mesh != nullptr && shader != nullptr)
  {
    shader->bind();

    auto itModel = shader->Uniforms.find(mgl::MODEL_MATRIX);
    if (itModel != shader->Uniforms.end())
    {
      glUniformMatrix4fv(itModel->second.index, 1, GL_FALSE, glm::value_ptr(worldMatrix));
    }

    auto itTrans = shader->Uniforms.find("isTransparent");
    if (itTrans != shader->Uniforms.end())
    {
      glUniform1i(itTrans->second.index, isTransparent ? 1 : 0);
    }

    if (!isTransparent)
    {
      auto itColor = shader->Uniforms.find("baseColor");
      if (itColor != shader->Uniforms.end())
      {
        glUniform3fv(itColor->second.index, 1, glm::value_ptr(baseColor));
      }
    }

    if (wireframeMode)
    {
      glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    if (isTransparent)
    {
      glEnable(GL_BLEND);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      glDepthMask(GL_FALSE);
    }

    mesh->draw();

    if (isTransparent)
    {
      glDepthMask(GL_TRUE);
      glDisable(GL_BLEND);
    }

    if (wireframeMode)
    {
      glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    shader->unbind();
  }

  for (const auto &child : children)
  {
    child->draw(nodeTransform);
  }
}