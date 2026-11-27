////////////////////////////////////////////////////////////////////////////////
//
// Basic Triangle rendering
//
// This program demonstrates fundamental Modern OpenGL concepts by rendering
// two triangle instances directly in Clip Space. It serves as an introductory
// example for understanding the OpenGL graphics pipeline and basic shader
// programming.
//
// Key Concepts Demonstrated:
// - Vertex Array Objects (VAOs) and Vertex Buffer Objects (VBOs)
// - Shader program creation and management
// - Attribute and uniform handling
// - Basic transformation matrices
// - Clip space rendering without model/view/projection matrices
//
// Copyright (c) 2013-26 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#include <cstddef>
#include <memory>
#include <vector>

#include <mgl.hpp> // IWYU pragma: keep

#define CLIP_SPACE_NORMALIZE 0.9

////////////////////////////////////////////////////////////////////////// MYAPP

struct Shape {
  GLfloat Vertices[4][4];
  GLuint noVertices = 4;
  GLuint VaoId = 0, VboId = 0, EboId = 0;
  GLuint noIndices = 6;
  GLubyte Indices[6];
};

struct ShapeInstance {
  const Shape *shape;
  glm::vec4 color;
  glm::vec3 position;
  glm::vec3 scale;
  float rotation = 0.0f;
};


class MyApp : public mgl::App {
public:
  MyApp() = default;
  ~MyApp() override = default;

  void initCallback(GLFWwindow *win) override;
  void displayCallback(GLFWwindow *win, double elapsed) override;
  void windowCloseCallback(GLFWwindow *win) override;

private:
  const GLuint POSITION = 0;
  std::unique_ptr<mgl::ShaderProgram> Shaders = nullptr;
  GLint MatrixId, ColorId;
  Shape square = {
       .Vertices = {{-0.5f, -0.5f, 0.0f, 1.0f},
                    {0.5f, -0.5f, 0.0f, 1.0f},
                    {0.5f, 0.5f, 0.0f, 1.0f},
                    {-0.5f, 0.5f, 0.0f, 1.0f}
       },
       .Indices = {
                 0, 1, 2,
                 2, 3, 0
       }
  };
  
  Shape triangle = {
       .Vertices = {{-0.333f, -0.333f, 0.0f, 1.0f},
                    {0.667f, -0.333f, 0.0f, 1.0f},
                    {-0.333f, 0.667f, 0.0f, 1.0f},
                    {0.0f, 0.0f, 0.0f, 0.0f}
       },
       .noVertices = 3,
       .noIndices = 3,
       .Indices = {
                0, 1, 2
       }
  };
  
  Shape parallelogram = {
       .Vertices = {{-0.25f, -0.25f, 0.0f, 1.0f},
                    {0.75f, -0.25f, 0.0f, 1.0f},
                    {0.25f, 0.25f, 0.0f, 1.0f},
                    {-0.75f, 0.25f, 0.0f, 1.0f}
       },
       .Indices = {
                0, 1, 2,
                2, 3, 0
       }
  };
  std::vector<ShapeInstance> sceneObjects = {
    { &square, {1.0f, 0.9f, 0.1f, 1.0f}, {-0.23f, -0.592f, 0.0f}, {0.25f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 0.25f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 1.0f}, 45.0f }, // 5
    
    { &triangle, {0.2f, 0.5f, 1.0f, 1.0f}, {0.0f, -0.8f, 0.0f}, {0.5f * CLIP_SPACE_NORMALIZE, 0.5f * CLIP_SPACE_NORMALIZE, 1.0f}, -135.0f }, // 7
    { &triangle, {1.0f, 0.5f, 1.0f, 1.0f}, {-0.123f, -0.26f, 0.0f}, {0.5f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 0.5f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 1.0f}, 180.0f }, // 2
    { &triangle, {0.7f, 0.2f, 0.4f, 1.0f}, {-0.337f, 0.1642f, 0.0f}, {0.5f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 0.5f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 1.0f}, 0.0f },  // 1
    { &triangle, {0.5f, 1.0f, 0.0f, 1.0f}, {-0.622f, -0.05f, 0.0f}, {0.25f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 0.25f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 1.0f}, -45.0f },  // 4
    { &triangle, {0.0f, 1.0f, 0.6f, 1.0f}, {-0.655f, 0.55f, 0.0f}, {0.25f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 0.25f * glm::sqrt(2.0f) * CLIP_SPACE_NORMALIZE, 1.0f}, 90.0f },  // 6

    { &parallelogram, {0.7f, 0.3f, 0.9f, 1.0f}, { 0.423f, -0.794f, 0.0f}, {0.5f * CLIP_SPACE_NORMALIZE, 0.5f * CLIP_SPACE_NORMALIZE, 1.0f}, 0.0f } // 3b
  };

  void initShape(Shape &s);
  void deleteShape(Shape &s);
  void createShaderProgram();
  void createBufferObjects();
  void destroyBufferObjects();
  void drawScene();
};

//////////////////////////////////////////////////////////////////////// SHADERs

void MyApp::createShaderProgram() {
  Shaders = std::make_unique<mgl::ShaderProgram>();
  Shaders->addShader(GL_VERTEX_SHADER, "clip-vs.glsl");
  Shaders->addShader(GL_FRAGMENT_SHADER, "clip-fs.glsl");

  Shaders->addAttribute(mgl::POSITION_ATTRIBUTE, POSITION);
  Shaders->addUniform("Matrix");
  Shaders->addUniform("uColor");

  Shaders->create();

  MatrixId = Shaders->Uniforms["Matrix"].index;
  ColorId = Shaders->Uniforms["uColor"].index;
}

//////////////////////////////////////////////////////////////////// VAOs & VBOs


void MyApp::initShape(Shape &s) {
  glGenVertexArrays(1, &s.VaoId);
  glBindVertexArray(s.VaoId);
  {
    glGenBuffers(1, &s.VboId);
    glBindBuffer(GL_ARRAY_BUFFER, s.VboId);
    {
      glBufferData(GL_ARRAY_BUFFER, s.noVertices * 4 * sizeof(GLfloat),
                   s.Vertices, GL_STATIC_DRAW);

      glEnableVertexAttribArray(POSITION);
      glVertexAttribPointer(POSITION, 4, GL_FLOAT, GL_FALSE,
                            4 * sizeof(GLfloat), reinterpret_cast<GLvoid*>(0));
    }

    glGenBuffers(1, &s.EboId);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s.EboId);
    {
      glBufferData(GL_ELEMENT_ARRAY_BUFFER, s.noIndices * sizeof(GLubyte),
                   s.Indices, GL_STATIC_DRAW);
    }
  }
  glBindVertexArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void MyApp::deleteShape(Shape &s) {
  glDeleteVertexArrays(1, &s.VaoId);
  glDeleteBuffers(1, &s.VboId);
  glDeleteBuffers(1, &s.EboId);
}

void MyApp::createBufferObjects() {
  initShape(square);
  initShape(triangle);
  initShape(parallelogram);
}

void MyApp::destroyBufferObjects() {
  deleteShape(square);
  deleteShape(triangle);
  deleteShape(parallelogram);
}

////////////////////////////////////////////////////////////////////////// SCENE

void MyApp::drawScene() {
  Shaders->bind();

  for (const auto& obj : sceneObjects) {
    glm::mat4 M = glm::mat4(1.0f);
    M = glm::translate(M, obj.position);
    M = glm::rotate(M, glm::radians(obj.rotation), glm::vec3(0.0f, 0.0f, 1.0f));
    M = glm::scale(M, obj.scale);

    glUniformMatrix4fv(MatrixId, 1, GL_FALSE, glm::value_ptr(M));
    glUniform4fv(ColorId, 1, glm::value_ptr(obj.color));

    glBindVertexArray(obj.shape->VaoId);
    glDrawElements(GL_TRIANGLES, obj.shape->noIndices, GL_UNSIGNED_BYTE,
                   reinterpret_cast<GLvoid*>(0));
  }

  glBindVertexArray(0);
  Shaders->unbind();
}
////////////////////////////////////////////////////////////////////// CALLBACKS

void MyApp::initCallback(GLFWwindow *win [[maybe_unused]]) {
  createBufferObjects();
  createShaderProgram();
}

void MyApp::windowCloseCallback(GLFWwindow *win [[maybe_unused]]) {
  destroyBufferObjects();
}

void MyApp::displayCallback(GLFWwindow *win [[maybe_unused]],
                            double elapsed [[maybe_unused]]) {
  drawScene();
}

/////////////////////////////////////////////////////////////////////////// MAIN

int main() {
  mgl::Engine &engine = mgl::Engine::getInstance();
  engine.setApp(std::make_unique<MyApp>());
  engine.setOpenGL(4, 6);
  engine.setWindow(600, 600, "Assignment 2 Group 23", 0, 1);
  engine.init();
  engine.run();
  return EXIT_SUCCESS;
}

//////////////////////////////////////////////////////////////////////////// END
