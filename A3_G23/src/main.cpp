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

  std::unique_ptr<mgl::ShaderProgram> Shaders;
  std::unique_ptr<mgl::Camera> Camera;
  GLint ModelMatrixId = -1;
  std::vector<std::unique_ptr<mgl::Mesh>> meshes;

  // scene graph
  std::unique_ptr<SceneNode> root;
  std::vector<SceneNode *> pieceNodes;
  OrbitalCamera cameras[2] = {OrbitalCamera(glm::vec3(-QUARTER, 92.0f, 0.0f)), OrbitalCamera(glm::vec3(0.0f, 32.5f, 0.0f))};
  int activeCamera = 0;
  bool isKangarooConfiguration = true;

  void createMeshes();
  void createShaderPrograms();
  void createSceneGraph();
  void createCamera();
  void drawScene();
};

///////////////////////////////////////////////////////////////////////// MESHES

void MyApp::createMeshes()
{
  std::string mesh_dir = "../../A3_G23/assets/";

  std::vector<std::string> mesh_files = {
      "table.obj",
      "triangle1.obj",
      "triangle2.obj",
      "parallelogram3a.obj",
      "triangle4.obj",
      "square5.obj",
      "triangle6.obj",
      "triangle7.obj",
  };

  for (const std::string &mesh_file : mesh_files)
  {
    std::string mesh_fullname = mesh_dir + mesh_file;

    auto newMesh = std::make_unique<mgl::Mesh>();
    newMesh->create(mesh_fullname);

    meshes.push_back(std::move(newMesh));
  }
}

///////////////////////////////////////////////////////////////////////// SHADER

void MyApp::createShaderPrograms()
{
  Shaders = std::make_unique<mgl::ShaderProgram>();
  Shaders->addShader(GL_VERTEX_SHADER, "vs.glsl");
  Shaders->addShader(GL_FRAGMENT_SHADER, "fs.glsl");

  Shaders->addAttribute(mgl::POSITION_ATTRIBUTE, mgl::Mesh::POSITION);

  bool hasAnyNormals = false;
  bool hasAnyTexcoords = false;

  for (const auto &mesh : meshes)
  {
    if (mesh->hasNormals())
    {
      hasAnyNormals = true;
    }
    if (mesh->hasTexcoords())
    {
      hasAnyTexcoords = true;
    }
  }

  if (hasAnyNormals)
  {
    Shaders->addAttribute(mgl::NORMAL_ATTRIBUTE, mgl::Mesh::NORMAL);
  }

  if (hasAnyTexcoords)
  {
    Shaders->addAttribute(mgl::TEXCOORD_ATTRIBUTE, mgl::Mesh::TEXCOORD);
  }

  Shaders->addUniform(mgl::MODEL_MATRIX);
  Shaders->addUniformBlock(mgl::CAMERA_BLOCK, UBO_BP);
  Shaders->addUniform("baseColor");
  Shaders->create();

  ModelMatrixId = Shaders->Uniforms[mgl::MODEL_MATRIX].index;
}

///////////////////////////////////////////////////////////////////////// SCENE GRAPH

void MyApp::createSceneGraph()
{
  root = std::make_unique<SceneNode>(meshes[0].get(), Shaders.get());

  for (size_t i = 1; i < meshes.size(); i++)
  {
    auto node = std::make_unique<SceneNode>(meshes[i].get(), Shaders.get());
    SceneNode *rawPtr = root->addChild(std::move(node));
    pieceNodes.push_back(rawPtr);
  }

  // BOX CONFIGURATION

  pieceNodes[0]->boxConfiguration = {
      glm::vec3(-HALF, 32.5f, 0.0f),
      glm::angleAxis(glm::radians(-90.0f), Y_AXIS)};

  pieceNodes[1]->boxConfiguration = {
      glm::vec3(0.0f, 32.5f, -HALF),
      glm::angleAxis(glm::radians(180.0f), Y_AXIS)};

  pieceNodes[2]->boxConfiguration = {
      glm::vec3(-EIGHTH, 32.5f, HALF - EIGHTH)};

  pieceNodes[3]->boxConfiguration = {
      glm::vec3(0.0f, 32.5f, QUARTER)};

  pieceNodes[4]->boxConfiguration = {
      glm::vec3(QUARTER, 32.5f, 0.0f)};

  pieceNodes[5]->boxConfiguration = {
      glm::vec3(HALF, 32.5f, -QUARTER),
      glm::angleAxis(glm::radians(90.0f), Y_AXIS)};

  pieceNodes[6]->boxConfiguration = {
      glm::vec3(QUARTER, 32.5f, QUARTER),
      glm::angleAxis(glm::radians(-135.0f), Y_AXIS)};

  // KANGAROO CONFIGURATION


  pieceNodes[0]->kangarooConfiguration = {// triangle 1
                                          glm::vec3(DIAG_QUARTER, 0.0f, -DIAG_QUARTER -92.0f),
                                          glm::angleAxis(glm::radians(135.0f), Y_AXIS)};

  pieceNodes[1]->kangarooConfiguration = {// triangle 2
                                          glm::vec3(DIAG_QUARTER, 0.0f, DIAG_QUARTER-92.0f),
                                          glm::angleAxis(glm::radians(-45.0f), Y_AXIS)};

  pieceNodes[2]->kangarooConfiguration = {// parallelogram 3b
                                          glm::vec3(DIAG_HALF + DIAG_QUARTER + EIGHTH * 0.44f, 0.0f, DIAG_HALF + DIAG_EIGHTH - EIGHTH * 0.275f-92.0f),
                                          glm::angleAxis(glm::radians(180.0f), Z_AXIS)};

  pieceNodes[3]->kangarooConfiguration = {// triangle 4
                                          glm::vec3(0.0f, 0.0f, -92.0f),
                                          glm::angleAxis(glm::radians(90.0f), Y_AXIS)};

  pieceNodes[4]->kangarooConfiguration = {// square 5
                                          glm::vec3(DIAG_QUARTER + EIGHTH * 0.165f, 0.0f, DIAG_HALF - EIGHTH * 0.585f-92.0f),
                                          glm::angleAxis(glm::radians(180.0f), Z_AXIS)};

  pieceNodes[5]->kangarooConfiguration = {// triangle 6
                                          glm::vec3(-DIAG_EIGHTH, 0.0f, -HALF - DIAG_EIGHTH-92.0f),
                                          glm::angleAxis(glm::radians(-45.0f), Y_AXIS)};

  pieceNodes[6]->kangarooConfiguration = {// triangle 7
                                          glm::vec3(DIAG_HALF - EIGHTH * 0.56f, 0.0f, DIAG_HALF + DIAG_EIGHTH + EIGHTH * 0.725f-92.0f),
                                          glm::quat(1.0f, 0.0f, 0.0f, 0.0f)};


  glm::quat standUpRot = glm::angleAxis(glm::radians(180.0f), Y_AXIS) *
                         glm::angleAxis(glm::radians(90.0f), X_AXIS);

  for (auto *node : pieceNodes)
  {
    node->kangarooConfiguration.position = (node->kangarooConfiguration.position * standUpRot);
    node->kangarooConfiguration.rotation = standUpRot * node->kangarooConfiguration.rotation;
  }

  pieceNodes[0]->baseColor = glm::vec3(0.85f, 0.05f, 0.08f); // Vermelho (tringle 1)
  pieceNodes[1]->baseColor = glm::vec3(0.05f, 0.22f, 0.85f); // Azul vivo (triangle 2)
  pieceNodes[2]->baseColor = glm::vec3(0.95f, 0.82f, 0.05f); // Amarelo vivo (paralelogram 3a)
  pieceNodes[3]->baseColor = glm::vec3(0.05f, 0.65f, 0.20f); // Verde (triangle 4)
  pieceNodes[4]->baseColor = glm::vec3(0.88f, 0.12f, 0.58f); // Magenta (square 5)
  pieceNodes[5]->baseColor = glm::vec3(0.42f, 0.08f, 0.80f); // Roxo (triangle 6)
  pieceNodes[6]->baseColor = glm::vec3(0.04f, 0.62f, 0.65f); // Azul acizentado (triangle 7)

  root->toggleConfiguration(true);
}

///////////////////////////////////////////////////////////////////////// CAMERA

// Eye(5,5,5) Center(0,0,0) Up(0,1,0)
const glm::mat4 ViewMatrix1 =
    glm::lookAt(glm::vec3(0.0f, 200.0f, 0.5f), glm::vec3(0.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 1.0f, 0.0f));

// Eye(-5,-5,-5) Center(0,0,0) Up(0,1,0)
const glm::mat4 ViewMatrix2 =
    glm::lookAt(glm::vec3(-5.0f, -5.0f, -5.0f), glm::vec3(0.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 1.0f, 0.0f));

// Orthographic LeftRight(-2,2) BottomTop(-2,2) NearFar(1,10)
const glm::mat4 ProjectionMatrix1 =
    glm::ortho(-2.0f, 2.0f, -2.0f, 2.0f, 1.0f, 10.0f);

// Perspective Fovy(30) Aspect(640/480) NearZ(1) FarZ(10)
const glm::mat4 ProjectionMatrix2 =
    glm::perspective(glm::radians(60.0f), 640.0f / 480.0f, 1.0f, 350.0f);

void MyApp::createCamera()
{
  mgl::Engine &engine = mgl::Engine::getInstance();
  int height = engine.WindowHeight, width = engine.WindowWidth;
  float aspectRatio = (height > 0) ? static_cast<float>(width) / height : 1.0f;
  Camera = std::make_unique<mgl::Camera>(UBO_BP);
  Camera->setViewMatrix(cameras[activeCamera].getViewMatrix());
  Camera->setProjectionMatrix(cameras[activeCamera].getProjectionMatrix(aspectRatio));
}

/////////////////////////////////////////////////////////////////////////// DRAW

glm::mat4 ModelMatrix(1.0f);

void MyApp::drawScene()
{
  ModelMatrix = glm::mat4(1.0f);

  mgl::Engine &engine = mgl::Engine::getInstance();
  int height = engine.WindowHeight, width = engine.WindowWidth;
  float aspectRatio = (height > 0) ? static_cast<float>(width) / height : 1.0f;
  Camera->setViewMatrix(cameras[activeCamera].getViewMatrix());
  Camera->setProjectionMatrix(cameras[activeCamera].getProjectionMatrix(aspectRatio));
  if (root)
  {
    root->draw(glm::translate(glm::mat4(1.0f), cameras[activeCamera].sceneOffset));
  }
}

////////////////////////////////////////////////////////////////////// CALLBACKS

void MyApp::initCallback(GLFWwindow *win [[maybe_unused]])
{
  createMeshes();
  createShaderPrograms(); // after mesh;
  createSceneGraph();
  createCamera();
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
      root->setAnimationDirection(-1); // box direction
    else if (action == GLFW_RELEASE)
      root->setAnimationDirection(0);
  }
  else if (key == GLFW_KEY_RIGHT)
  {
    if (action == GLFW_PRESS)
      root->setAnimationDirection(1); // pickagram direction
    else if (action == GLFW_RELEASE)
      root->setAnimationDirection(0);
  }
}

void MyApp::windowSizeCallback(GLFWwindow *win [[maybe_unused]],
                               int width [[maybe_unused]],
                               int height [[maybe_unused]]) {
  if (width == 0 || height == 0) return; // minimized
  glViewport(0, 0, width, height);
}

/////////////////////////////////////////////////////////////////////////// MAIN

int main()
{

  mgl::Engine &engine = mgl::Engine::getInstance();
  engine.setApp(std::make_unique<MyApp>());
  engine.setOpenGL(4, 6);
  engine.setWindow(1200, 1200, "A3_G23", 0, 1);
  engine.init();
  engine.run();
  return EXIT_SUCCESS;
}

////////////////////////////////////////////////////////////////////////////////
