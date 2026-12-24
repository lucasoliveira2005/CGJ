////////////////////////////////////////////////////////////////////////////////
//
// Textures
//
// Copyright (c) 2022-25 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#ifndef MGL_TEXTURE_HPP
#define MGL_TEXTURE_HPP

#include "mglGL.hpp" // IWYU pragma: keep
#include "mglSampler.hpp"
#include "mglShader.hpp"

#include <iostream>
#include <vector>
#include <cassert>

namespace mgl
{

  class Texture;
  class Texture2D;
  struct TextureInfo;

  //////////////////////////////////////////////////////////////////////// TEXTURE

  class Texture
  {
  protected:
    GLuint id;
    void destroy();

  public:
    Texture();
    virtual ~Texture();

    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;
    Texture(Texture &&other) noexcept;
    Texture &operator=(Texture &&other) noexcept;

    virtual void bind() const = 0;
    virtual void unbind() const = 0;
  };

  //////////////////////////////////////////////////////////////////// TextureInfo

  struct TextureInfo
  {
    GLenum unit;                // GL_TEXTUREi
    GLuint index;               // sampler index in shader
    std::string uniform;        // uniform name in shader
    Texture *texture = nullptr; // Texture (engine object)
    Sampler *sampler = nullptr; // Sampler (engine object)

    TextureInfo(GLuint index, const std::string &uniform, Texture *texture,
                Sampler *sampler);
    void updateShader(ShaderProgram *shader);
  };

  /////////////////////////////////////////////////////////////////////// TEXTURES

  class Texture2D : public Texture
  {
  public:
    void bind() const override;
    void unbind() const override;
    void load(const std::string &filename);
  };

  class TextureCubeMap : public Texture
  {
  public:
    void bind() const override;
    void unbind() const override;
    void loadCubeMap(const std::string &prefix, const std::string &suffix);
  };

  ///////////////////////////////////////////////////////////////////////////////
} // namespace mgl

#endif /* MGL_TEXTURE_HPP */
