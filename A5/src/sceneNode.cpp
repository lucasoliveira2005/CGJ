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
  if (!active)
    return;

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

    auto itColor = shader->Uniforms.find("baseColor");
    if (itColor != shader->Uniforms.end())
    {
      glUniform3fv(itColor->second.index, 1, glm::value_ptr(baseColor));
    }

    auto itShininess = shader->Uniforms.find("shininess");
    if (itShininess != shader->Uniforms.end())
    {
      glUniform1f(itShininess->second.index, shininess);
    }

    auto itIOR = shader->Uniforms.find("refractiveIndex");
    if (itIOR != shader->Uniforms.end())
    {
      glUniform1f(itIOR->second.index, refractiveIndex);
    }

    auto itF0 = shader->Uniforms.find("f0");
    if (itF0 != shader->Uniforms.end())
    {
      glUniform1f(itF0->second.index, baseReflectivity);
    }

    auto itOpacity = shader->Uniforms.find("alpha");
    if (itOpacity != shader->Uniforms.end())
    {
      glUniform1f(itOpacity->second.index, alpha);
    }

    if (wireframeMode)
      glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    if (isTransparent)
      glDepthMask(GL_FALSE);

    if (cullBackFaces)
    {
      glEnable(GL_CULL_FACE);
      glCullFace(GL_BACK);
    }

    if (additiveBlend)
      glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    mesh->draw();

    if (additiveBlend)
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (cullBackFaces)
      glDisable(GL_CULL_FACE);

    if (isTransparent)
      glDepthMask(GL_TRUE);

    if (wireframeMode)
      glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    shader->unbind();
  }

  for (const auto &child : children)
  {
    child->draw(nodeTransform);
  }
}