////////////////////////////////////////////////////////////////////////////////
//
// Textures
//
// Copyright (c) 2022-26 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#include "./mglTexture.hpp"

#include "./mglSampler.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "./stb_image.h"

namespace mgl
{

  //////////////////////////////////////////////////////////////////// TextureInfo

  TextureInfo::TextureInfo(GLuint _index, const std::string &_uniform,
                           Texture *_texture, Sampler *_sampler)
      : unit(GL_TEXTURE0 + _index), index(_index), uniform(_uniform),
        texture(_texture), sampler(_sampler)
  {
    assert(index < GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS);
  }

  void TextureInfo::updateShader(ShaderProgram *shader)
  {
    assert(shader != nullptr);
    assert(texture != nullptr);
    assert(sampler != nullptr);
    assert(shader->Uniforms.find(uniform) != shader->Uniforms.end());

    glActiveTexture(unit);
    texture->bind();
    sampler->bind(index);

    glUniform1i(shader->Uniforms.at(uniform).index, static_cast<GLint>(index));
  }

  //////////////////////////////////////////////////////////////////////// Texture

  Texture::Texture() : id(0) {}

  Texture::~Texture() { destroy(); }

  void Texture::destroy()
  {
    if (id != 0)
    {
      glDeleteTextures(1, &id);
      id = 0;
    }
  }

  Texture::Texture(Texture &&other) noexcept : id(other.id) { other.id = 0; }

  Texture &Texture::operator=(Texture &&other) noexcept
  {
    if (this != &other)
    {
      destroy();
      id = other.id;
      other.id = 0;
    }
    return *this;
  }

  ////////////////////////////////////////////////////////////////////// Texture2D

  void Texture2D::bind() const { glBindTexture(GL_TEXTURE_2D, id); }

  void Texture2D::unbind() const { glBindTexture(GL_TEXTURE_2D, 0); }

  void Texture2D::load(const std::string &filename)
  {
    destroy();
    stbi_set_flip_vertically_on_load(true);
    int width, height, channels;
    std::cout << "Loading image file " << filename << "... ";
    unsigned char *image =
        stbi_load(filename.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (image == nullptr)
    {
      std::cout << "error." << std::endl;
      throw std::runtime_error("Failed to load image.");
    }
    else
    {
      std::cout << "ok. " << std::endl;
    }

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, image);

    glGenerateMipmap(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, 0);

    stbi_image_free(image);
  }

  ///////////////////////////////////////////////////////////////// TextureCubeMap

  void TextureCubeMap::bind() const { glBindTexture(GL_TEXTURE_CUBE_MAP, id); }

  void TextureCubeMap::unbind() const { glBindTexture(GL_TEXTURE_CUBE_MAP, 0); }

  struct CubemapData
  {
    const char *id;
    const GLenum target;
  };

  static const CubemapData CUBEMAP_TEXTURES[] = {
      {"px", GL_TEXTURE_CUBE_MAP_POSITIVE_X},
      {"nx", GL_TEXTURE_CUBE_MAP_NEGATIVE_X},
      {"py", GL_TEXTURE_CUBE_MAP_POSITIVE_Y},
      {"ny", GL_TEXTURE_CUBE_MAP_NEGATIVE_Y},
      {"pz", GL_TEXTURE_CUBE_MAP_POSITIVE_Z},
      {"nz", GL_TEXTURE_CUBE_MAP_NEGATIVE_Z}};

  void TextureCubeMap::loadCubeMap(const std::string &prefix, const std::string &suffix)
  {
    destroy();
    stbi_set_flip_vertically_on_load(false);
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);

    for (const auto &t : CUBEMAP_TEXTURES)
    {
      std::string filename = prefix + t.id + suffix;
      int width, height, channels;
      std::cout << "Loading cubemap file " << filename << "... ";
      unsigned char *image =
          stbi_load(filename.c_str(), &width, &height, &channels, STBI_rgb_alpha);
      if (image == nullptr)
      {
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
        destroy();
        std::cout << "error." << std::endl;
        throw std::runtime_error("Failed to load cube map image.");
      }
      else
      {
        std::cout << "ok. " << std::endl;
      }
      glTexImage2D(t.target, 0, GL_RGBA, width, height, 0, GL_RGBA,
                   GL_UNSIGNED_BYTE, image);
      stbi_image_free(image);
    }
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
  }

} // namespace mgl
