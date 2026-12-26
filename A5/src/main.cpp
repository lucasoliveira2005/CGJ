////////////////////////////////////////////////////////////////////////////////
//
//  Loading meshes from external files
//
// Copyright (c) 2023-26 by Carlos Martinho
//
// INTRODUCES:
// MODEL DATA, ASSIMP, mglMesh.hpp
//
////////////////////////////////////////////////////////////////////////////////

#include "../mgl/mgl.hpp" // IWYU pragma: keep
#include "sceneNode.hpp"  // IWYU pragma: keep
#include "orbital.hpp"

#include <memory>
#include <vector>

#include <glm/gtx/string_cast.hpp>

std::string assetsDir = "../../A5/assets/";

const glm::vec3 X_AXIS(1.0f, 0.0f, 0.0f);
const glm::vec3 Y_AXIS(0.0f, 1.0f, 0.0f);
const glm::vec3 Z_AXIS(0.0f, 0.0f, 1.0f);

const float HALF = 44.5f;     // metade do lado do quadrado (89 / 2)
const float QUARTER = 22.25f; // um quarto do lado (89 / 4)
const float EIGHTH = 11.125f; // um oitavo do lado (89 / 8)

const float SQRT2 = std::sqrt(2.0f);
const float DIAG_HALF = HALF * SQRT2;       // L * sqrt(2) / 2
const float DIAG_QUARTER = QUARTER * SQRT2; // L * sqrt(2) / 4
const float DIAG_EIGHTH = EIGHTH * SQRT2;   // L * sqrt(2) / 8

struct DirLight
{
  glm::vec3 direction;
  glm::vec3 ambient;
  glm::vec3 diffuse;
  glm::vec3 specular;
};

struct PointLight
{
  glm::vec3 position;
  float constant;
  float linear;
  float quadratic;
  glm::vec3 ambient;
  glm::vec3 diffuse;
  glm::vec3 specular;
};

////////////////////////////////////////////////////////////////////////// MYAPP

class MyApp : public mgl::App
{
public:
  void initCallback(GLFWwindow *win) override;
  void displayCallback(GLFWwindow *win, double elapsed) override;
  void mouseButtonCallback(GLFWwindow *win, int button, int action, int mods) override;
  void cursorCallback(GLFWwindow *win, double xpos, double ypos) override;
  void scrollCallback(GLFWwindow *win, double xoffset, double yoffset) override;
  void keyCallback(GLFWwindow *win, int key, int scancode, int action, int mods) override;
  void windowSizeCallback(GLFWwindow *win, int width, int height) override;

private:
  const GLuint UBO_BP = 0;

  std::vector<std::unique_ptr<mgl::Mesh>> meshes;
  std::unique_ptr<mgl::Mesh> skyBoxMesh;
  std::unique_ptr<mgl::Camera> Camera;
  std::unique_ptr<mgl::ShaderProgram> ShaderNoise;
  std::unique_ptr<mgl::ShaderProgram> ShaderPhong;
  std::unique_ptr<mgl::ShaderProgram> ShaderFresnel;
  std::unique_ptr<mgl::ShaderProgram> SkyboxShader;

  // scene graph
  std::unique_ptr<SceneNode> root;
  std::vector<SceneNode *> pieceNodes;

  OrbitalCamera cameras[2] = {
      OrbitalCamera(glm::vec3(50.0f, 30.0f, 0.0f), 750.0f, 35.0f, 30.0f),
      OrbitalCamera(glm::vec3(0.0f, 10.0f, 0.0f), 200.0f, -25.0f, 20.0f)};

  int activeCamera = 0;
  bool isKangarooConfiguration = true;

  DirLight dirLight;
  PointLight pointLight;
  mgl::TextureCubeMap *cubemap = nullptr;
  mgl::LinearSampler *cubeSampler = nullptr;
  mgl::TextureInfo *envMapInfo = nullptr;

  void createMeshes();
  void createShaderPrograms();
  void createSceneGraph();
  void createCamera();
  void createLights();
  void updateLights(mgl::ShaderProgram *shader, const glm::vec3 &cameraPos);
  void createTextures();
  void createSkybox();
  void drawScene();
};

///////////////////////////////////////////////////////////////////////// MESHES

void MyApp::createMeshes()
{
  std::vector<std::string> mesh_files = {
      "woodenCoaster.obj",
      "beerFoam.obj",
      "beerLiquid.obj",
      "beerMug.obj"};

  skyBoxMesh = std::make_unique<mgl::Mesh>();
  skyBoxMesh->create(assetsDir + "cube.obj");
  for (const std::string &mesh_file : mesh_files)
  {
    std::string mesh_fullname = assetsDir + mesh_file;

    auto newMesh = std::make_unique<mgl::Mesh>();
    newMesh->create(mesh_fullname);

    meshes.push_back(std::move(newMesh));
  }
}

///////////////////////////////////////////////////////////////////////// SHADER

void MyApp::createShaderPrograms()
{
  bool hasAnyNormals = false;
  bool hasAnyTexcoords = false;

  for (const auto &mesh : meshes)
  {
    if (mesh->hasNormals())
      hasAnyNormals = true;
    if (mesh->hasTexcoords())
      hasAnyTexcoords = true;
  }

  auto addLightUniforms = [](mgl::ShaderProgram *shader)
  {
    shader->addUniform("viewPos");
    shader->addUniform("shininess");

    shader->addUniform("dirLight.direction");
    shader->addUniform("dirLight.ambient");
    shader->addUniform("dirLight.diffuse");
    shader->addUniform("dirLight.specular");

    shader->addUniform("pointLight.position");
    shader->addUniform("pointLight.ambient");
    shader->addUniform("pointLight.diffuse");
    shader->addUniform("pointLight.specular");
    shader->addUniform("pointLight.constant");
    shader->addUniform("pointLight.linear");
    shader->addUniform("pointLight.quadratic");
  };

  ShaderNoise = std::make_unique<mgl::ShaderProgram>();
  ShaderNoise->addShader(GL_VERTEX_SHADER, "phong-vs.glsl");
  ShaderNoise->addShader(GL_FRAGMENT_SHADER, "simplexNoise-fs.glsl");

  ShaderNoise->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
  if (hasAnyNormals)
    ShaderNoise->addAttribute(mgl::NORMAL_ATTRIBUTE, mgl::Mesh::NORMAL);
  if (hasAnyTexcoords)
    ShaderNoise->addAttribute(mgl::TEXCOORD_ATTRIBUTE, mgl::Mesh::TEXCOORD);

  ShaderNoise->addUniform(mgl::MODEL_MATRIX);
  ShaderNoise->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);
  addLightUniforms(ShaderNoise.get());
  ShaderNoise->create();

  ShaderPhong = std::make_unique<mgl::ShaderProgram>();
  ShaderPhong->addShader(GL_VERTEX_SHADER, "phong-vs.glsl");
  ShaderPhong->addShader(GL_FRAGMENT_SHADER, "phong-fs.glsl");

  ShaderPhong->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
  if (hasAnyNormals)
    ShaderPhong->addAttribute(mgl::NORMAL_ATTRIBUTE, mgl::Mesh::NORMAL);
  if (hasAnyTexcoords)
    ShaderPhong->addAttribute(mgl::TEXCOORD_ATTRIBUTE, mgl::Mesh::TEXCOORD);

  ShaderPhong->addUniform(mgl::MODEL_MATRIX);
  ShaderPhong->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);
  ShaderPhong->addUniform("baseColor");
  addLightUniforms(ShaderPhong.get());
  ShaderPhong->create();

  ShaderFresnel = std::make_unique<mgl::ShaderProgram>();
  ShaderFresnel->addShader(GL_VERTEX_SHADER, "fresnel-vs.glsl");
  ShaderFresnel->addShader(GL_FRAGMENT_SHADER, "fresnel-fs.glsl");

  ShaderFresnel->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
  if (hasAnyNormals)
    ShaderFresnel->addAttribute(mgl::NORMAL_ATTRIBUTE, mgl::Mesh::NORMAL);
  if (hasAnyTexcoords)
    ShaderFresnel->addAttribute(mgl::TEXCOORD_ATTRIBUTE, mgl::Mesh::TEXCOORD);

  ShaderFresnel->addUniform(mgl::MODEL_MATRIX);
  ShaderFresnel->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);
  addLightUniforms(ShaderFresnel.get());
  ShaderFresnel->addUniform("baseColor");
  ShaderFresnel->addUniform("skyBox");
  ShaderFresnel->addUniform("refractiveIndex");
  ShaderFresnel->addUniform("f0");
  ShaderFresnel->addUniform("alpha");
  ShaderFresnel->create();

  SkyboxShader = std::make_unique<mgl::ShaderProgram>();
  SkyboxShader->addShader(GL_VERTEX_SHADER, "skybox-vs.glsl");
  SkyboxShader->addShader(GL_FRAGMENT_SHADER, "skybox-fs.glsl");
  SkyboxShader->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);
  SkyboxShader->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);
  SkyboxShader->addUniform("uEnvMap");
  SkyboxShader->create();
}

///////////////////////////////////////////////////////////////////////// SCENE GRAPH

void MyApp::createSceneGraph()
{
  root = std::make_unique<SceneNode>(meshes[0].get(), ShaderNoise.get()); // woodenCoaster

  SceneNode *rawPtr;

  std::unique_ptr<SceneNode> beerFoam = std::make_unique<SceneNode>(meshes[1].get(), ShaderPhong.get());
  rawPtr = root->addChild(std::move(beerFoam));
  pieceNodes.push_back(rawPtr);

  std::unique_ptr<SceneNode> beerLiquid = std::make_unique<SceneNode>(meshes[2].get(), ShaderFresnel.get());
  rawPtr = root->addChild(std::move(beerLiquid));
  pieceNodes.push_back(rawPtr);

  std::unique_ptr<SceneNode> beerMug = std::make_unique<SceneNode>(meshes[3].get(), ShaderFresnel.get());
  rawPtr = root->addChild(std::move(beerMug));
  pieceNodes.push_back(rawPtr);

  pieceNodes[0]->configuration1 = {glm::vec3(0.0f, 10.0f, 0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f)}; // beerFoam
  pieceNodes[1]->configuration1 = {glm::vec3(0.0f, 10.0f, 0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f)}; // beerLiquid
  pieceNodes[2]->configuration1 = {glm::vec3(0.0f, 15.0f, 0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f)}; // beerMug

  pieceNodes[0]->configuration2 = {glm::vec3(0.0f, 10.0f, 0.0f), glm::quat(0.0f, 0.0f, 1.0f, 0.0f)}; // beerFoam
  pieceNodes[1]->configuration2 = {glm::vec3(0.0f, 10.0f, 0.0f), glm::quat(0.0f, 0.0f, 1.0f, 0.0f)}; // beerLiquid
  pieceNodes[2]->configuration2 = {glm::vec3(0.0f, 15.0f, 0.0f), glm::quat(0.0f, 0.0f, 1.0f, 0.0f)}; // beerMug

  // FLAGS
  //pieceNodes[1]->isTransparent = true; // beerLiquid
  pieceNodes[2]->isTransparent = true; // beerMug

  pieceNodes[2]->isTransparent = true; // beerMug
  pieceNodes[2]->cullBackFaces = true;
  pieceNodes[2]->additiveBlend = false;

  // TRANSFORMATIONS
  root->transformMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(250.0f, 50.0f, 250.0f));
  pieceNodes[0]->transformMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(2000.0f, 2000.0f, 2000.0f)); // beerFoam
  pieceNodes[1]->transformMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(1990.0f, 1590.0f, 1990.0f)); // beerLiquid
  pieceNodes[2]->transformMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(2000.0f, 2000.0f, 2000.0f)); // beerMug

  root->modelMatrix = root->configuration1.toMatrix();                    // woodenCoaster
  pieceNodes[0]->modelMatrix = pieceNodes[0]->configuration1.toMatrix();  // beerFoam
  pieceNodes[1]->modelMatrix = pieceNodes[1]->configuration1.toMatrix();  // beerLiquid
  pieceNodes[2]->modelMatrix = pieceNodes[2]->configuration1.toMatrix();  // beerMug

  // LIGHTS
  root->shininess = 8.0f;

  pieceNodes[0]->baseColor = glm::vec3(0.96f, 0.94f, 0.88f); // beerFoam
  pieceNodes[0]->shininess = 8.0f;

  pieceNodes[1]->baseColor = glm::vec3(0.95f, 0.65f, 0.1f); // beerLiquid
  pieceNodes[1]->shininess = 64.0f;

  pieceNodes[2]->baseColor = glm::vec3(0.55f, 0.62f, 0.70f); // beerMug
  pieceNodes[2]->shininess = 64.0f;

  // OBJECT PROPERTIES
  pieceNodes[1]->refractiveIndex = 1.33f; // beerLiquid
  pieceNodes[1]->baseReflectivity = 0.01f;
  pieceNodes[1]->alpha = 0.90f;

  pieceNodes[2]->refractiveIndex = 1.50f; // beerMug
  pieceNodes[2]->baseReflectivity = 0.16f;
  pieceNodes[2]->alpha = 0.12f;

  // TEMPORARY
  pieceNodes[1]->wireframeMode = false; // beerLiquid
  pieceNodes[2]->wireframeMode = false; // beerMug

  //pieceNodes[0]->active = false;
  //pieceNodes[1]->active = false;
  //pieceNodes[2]->active = false;
}

///////////////////////////////////////////////////////////////////////// CAMERA

void MyApp::createCamera()
{
  mgl::Engine &engine = mgl::Engine::getInstance();
  int height = engine.WindowHeight, width = engine.WindowWidth;
  float aspectRatio = (height > 0) ? static_cast<float>(width) / height : 1.0f;
  Camera = std::make_unique<mgl::Camera>(UBO_BP);
  Camera->setViewMatrix(cameras[activeCamera].getViewMatrix());
  Camera->setProjectionMatrix(cameras[activeCamera].getProjectionMatrix(aspectRatio));
}

///////////////////////////////////////////////////////////////////////// LIGHTS

void MyApp::createLights()
{
  // Luz Direcional:
  dirLight.direction = glm::vec3(-0.6f, -0.8f, -0.5f);
  dirLight.ambient = glm::vec3(0.25f, 0.25f, 0.28f);
  dirLight.diffuse = glm::vec3(0.7f, 0.7f, 0.7f);
  dirLight.specular = glm::vec3(0.5f, 0.5f, 0.5f);

  // Luz Pontual:
  pointLight.position = glm::vec3(2.0f, 2.5f, 2.0f);
  pointLight.ambient = glm::vec3(0.05f, 0.05f, 0.05f);
  pointLight.diffuse = glm::vec3(1.0f, 0.95f, 0.9f);
  pointLight.specular = glm::vec3(1.5f, 1.5f, 1.5f);
  pointLight.constant = 1.0f;
  pointLight.linear = 0.045f;
  pointLight.quadratic = 0.0075f;
}

void MyApp::updateLights(mgl::ShaderProgram *shader, const glm::vec3 &cameraPos)
{
  shader->bind();

  glUniform3fv(shader->Uniforms["viewPos"].index, 1, &cameraPos[0]);

  // Luz Direcional
  glUniform3fv(shader->Uniforms["dirLight.direction"].index, 1, &dirLight.direction[0]);
  glUniform3fv(shader->Uniforms["dirLight.ambient"].index, 1, &dirLight.ambient[0]);
  glUniform3fv(shader->Uniforms["dirLight.diffuse"].index, 1, &dirLight.diffuse[0]);
  glUniform3fv(shader->Uniforms["dirLight.specular"].index, 1, &dirLight.specular[0]);

  // Luz Pontual
  glUniform3fv(shader->Uniforms["pointLight.position"].index, 1, &pointLight.position[0]);
  glUniform3fv(shader->Uniforms["pointLight.ambient"].index, 1, &pointLight.ambient[0]);
  glUniform3fv(shader->Uniforms["pointLight.diffuse"].index, 1, &pointLight.diffuse[0]);
  glUniform3fv(shader->Uniforms["pointLight.specular"].index, 1, &pointLight.specular[0]);
  glUniform1f(shader->Uniforms["pointLight.constant"].index, pointLight.constant);
  glUniform1f(shader->Uniforms["pointLight.linear"].index, pointLight.linear);
  glUniform1f(shader->Uniforms["pointLight.quadratic"].index, pointLight.quadratic);

  shader->unbind();
}

void MyApp::createTextures()
{

  cubemap = new mgl::TextureCubeMap();
  cubemap->loadCubeMap(assetsDir, ".png");

  cubeSampler = new mgl::LinearSampler();
  cubeSampler->setWrapMode(GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);

  envMapInfo = new mgl::TextureInfo(0, "uEnvMap", cubemap, cubeSampler);
}

/////////////////////////////////////////////////////////////////////////// DRAW

void MyApp::drawScene()
{
  mgl::Engine &engine = mgl::Engine::getInstance();
  int height = engine.WindowHeight, width = engine.WindowWidth;
  float aspectRatio = (height > 0) ? static_cast<float>(width) / height : 1.0f;

  Camera->setViewMatrix(cameras[activeCamera].getViewMatrix());
  Camera->setProjectionMatrix(cameras[activeCamera].getProjectionMatrix(aspectRatio));

  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glDisable(GL_BLEND);
  glDepthMask(GL_FALSE);

  SkyboxShader->bind();
  if (envMapInfo)
  {
    envMapInfo->updateShader(SkyboxShader.get());
  }
  if (skyBoxMesh)
  {
    skyBoxMesh->draw();
  }
  SkyboxShader->unbind();

  glDepthMask(GL_TRUE);
  glEnable(GL_BLEND); // Ajusta o nome dos ficheiros se for diferente
  glEnable(GL_CULL_FACE);
  glEnable(GL_DEPTH_TEST);

  glm::vec3 cameraPos = cameras[activeCamera].getPosition();
  updateLights(ShaderPhong.get(), cameraPos);
  updateLights(ShaderFresnel.get(), cameraPos);
  updateLights(ShaderNoise.get(), cameraPos);

  if (root)
  {
    root->draw(glm::mat4(1.0f));
  }
}

////////////////////////////////////////////////////////////////////// CALLBACKS

void MyApp::initCallback(GLFWwindow *win [[maybe_unused]])
{
  createMeshes();
  createShaderPrograms(); // after mesh;
  createSceneGraph();
  createCamera();
  createLights();
  createTextures();

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
}

void MyApp::displayCallback(GLFWwindow *win [[maybe_unused]],
                            double elapsed [[maybe_unused]])
{
  if (root)
  {
    root->updateAnimation(static_cast<float>(elapsed));
  }
  drawScene();
}

void MyApp::mouseButtonCallback(GLFWwindow *win [[maybe_unused]],
                                int button [[maybe_unused]],
                                int action [[maybe_unused]],
                                int mods [[maybe_unused]])
{
  if (button == GLFW_MOUSE_BUTTON_RIGHT)
  {
    if (action == GLFW_PRESS)
    {
      double xpos, ypos;
      glfwGetCursorPos(win, &xpos, &ypos);
      cameras[activeCamera].startRotation(xpos, ypos);
    }
    else if (action == GLFW_RELEASE)
    {
      cameras[activeCamera].stopRotation();
    }
  }

  else if (button == GLFW_MOUSE_BUTTON_LEFT)
  {
    if (action == GLFW_PRESS)
    {
      double xpos, ypos;
      glfwGetCursorPos(win, &xpos, &ypos);
      cameras[activeCamera].startPanning(xpos, ypos);
    }
    else if (action == GLFW_RELEASE)
    {
      cameras[activeCamera].stopPanning();
    }
  }
}

void MyApp::cursorCallback(GLFWwindow *win [[maybe_unused]],
                           double xpos [[maybe_unused]],
                           double ypos [[maybe_unused]])
{
  cameras[activeCamera].updateCursor(xpos, ypos);
}

void MyApp::scrollCallback(GLFWwindow *win [[maybe_unused]],
                           double xoffset [[maybe_unused]],
                           double yoffset [[maybe_unused]])
{
  cameras[activeCamera].zoom(static_cast<float>(yoffset));
}

void MyApp::keyCallback(GLFWwindow *win [[maybe_unused]],
                        int key [[maybe_unused]],
                        int scancode [[maybe_unused]],
                        int action [[maybe_unused]],
                        int mods [[maybe_unused]])
{
  if (key == GLFW_KEY_ESCAPE)
  {
    glfwSetWindowShouldClose(win, GLFW_TRUE);
  }
  else if (key == GLFW_KEY_P && action == GLFW_PRESS)
  {
    cameras[activeCamera].toggleProjection();
  }
  else if (key == GLFW_KEY_C && action == GLFW_PRESS)
  {
    cameras[activeCamera].stopRotation();
    cameras[activeCamera].stopPanning();

    activeCamera ^= 1;
  }
  else if (key == GLFW_KEY_LEFT)
  {
    if (action == GLFW_PRESS)
      root->setAnimationDirection(1); // config2 direction
    else if (action == GLFW_RELEASE)
      root->setAnimationDirection(0);
  }
  else if (key == GLFW_KEY_RIGHT)
  {
    if (action == GLFW_PRESS)
      root->setAnimationDirection(-1); // config1 direction
    else if (action == GLFW_RELEASE)
      root->setAnimationDirection(0);
  }
}

void MyApp::windowSizeCallback(GLFWwindow *win [[maybe_unused]],
                               int width [[maybe_unused]],
                               int height [[maybe_unused]])
{
  if (width == 0 || height == 0)
    return;
  glViewport(0, 0, width, height);
}

/////////////////////////////////////////////////////////////////////////// MAIN

int main()
{

  mgl::Engine &engine = mgl::Engine::getInstance();
  engine.setApp(std::make_unique<MyApp>());
  engine.setOpenGL(4, 6);
  engine.setWindow(1920, 1080, "A5 Lucas Oliveira ist1120426", 0, 1);
  engine.init();
  engine.run();
  return EXIT_SUCCESS;
}
