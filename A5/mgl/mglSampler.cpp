////////////////////////////////////////////////////////////////////////////////
//
// Texture Sampler
//
// Copyright (c)2022-26 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#include "./mglSampler.hpp"

#include <iostream> // IWYU pragma: keep

namespace mgl {

////////////////////////////////////////////////////////////////////////////////

Sampler::Sampler() {
  glGenSamplers(1, &_samplerId);
  glSamplerParameteri(_samplerId, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glSamplerParameteri(_samplerId, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glSamplerParameteri(_samplerId, GL_TEXTURE_WRAP_R, GL_REPEAT);
}

Sampler::Sampler(Sampler &&other) noexcept : _samplerId(other._samplerId) {
  other._samplerId = 0;
}

Sampler &Sampler::operator=(Sampler &&other) noexcept {
  if (this != &other) {
    if (_samplerId != 0) {
      glDeleteSamplers(1, &_samplerId);
    }
    _samplerId = other._samplerId;
    other._samplerId = 0;
  }
  return *this;
}

Sampler::~Sampler() {
  if (_samplerId != 0) {
    glDeleteSamplers(1, &_samplerId);
  }
}

void Sampler::bind(GLuint unit) const { glBindSampler(unit, _samplerId); }

void Sampler::unbind(GLuint unit) const { glBindSampler(unit, 0); }

void Sampler::setWrapMode(GLint wrapS, GLint wrapT, GLint wrapR) {
  glSamplerParameteri(_samplerId, GL_TEXTURE_WRAP_S, wrapS);
  glSamplerParameteri(_samplerId, GL_TEXTURE_WRAP_T, wrapT);
  glSamplerParameteri(_samplerId, GL_TEXTURE_WRAP_R, wrapR);
}

NearestSampler::NearestSampler() {
  glSamplerParameteri(_samplerId, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glSamplerParameteri(_samplerId, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
}

LinearSampler::LinearSampler() {
  glSamplerParameteri(_samplerId, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glSamplerParameteri(_samplerId, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
}

NearestMipmapNearestSampler::NearestMipmapNearestSampler() {
  glSamplerParameteri(_samplerId, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glSamplerParameteri(_samplerId, GL_TEXTURE_MIN_FILTER,
                      GL_NEAREST_MIPMAP_NEAREST);
}

NearestMipmapLinearSampler::NearestMipmapLinearSampler() {
  glSamplerParameteri(_samplerId, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glSamplerParameteri(_samplerId, GL_TEXTURE_MIN_FILTER,
                      GL_NEAREST_MIPMAP_LINEAR);
}

LinearMipmapNearestSampler::LinearMipmapNearestSampler() {
  glSamplerParameteri(_samplerId, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glSamplerParameteri(_samplerId, GL_TEXTURE_MIN_FILTER,
                      GL_LINEAR_MIPMAP_NEAREST);
}

LinearMipmapLinearSampler::LinearMipmapLinearSampler() {
  glSamplerParameteri(_samplerId, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glSamplerParameteri(_samplerId, GL_TEXTURE_MIN_FILTER,
                      GL_LINEAR_MIPMAP_LINEAR);
}

LinearAnisotropicSampler::LinearAnisotropicSampler(GLfloat anisotropy) {
  glSamplerParameteri(_samplerId, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glSamplerParameteri(_samplerId, GL_TEXTURE_MIN_FILTER,
                      GL_LINEAR_MIPMAP_LINEAR);
  if (GLEW_EXT_texture_filter_anisotropic) {
    glSamplerParameterf(_samplerId, GL_TEXTURE_MAX_ANISOTROPY_EXT, anisotropy);
  }
}

// OpenGL 4.6 Core (extention otherwise)
MaxAnisotropicSampler::MaxAnisotropicSampler() {
  glSamplerParameteri(_samplerId, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glSamplerParameteri(_samplerId, GL_TEXTURE_MIN_FILTER,
                      GL_LINEAR_MIPMAP_LINEAR);
  if (GLEW_EXT_texture_filter_anisotropic) {
    GLfloat max = 0.0f;
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &max);
    glSamplerParameterf(_samplerId, GL_TEXTURE_MAX_ANISOTROPY_EXT, max);
#ifdef DEBUG
    std::cout << "Sampler set to maximum anisotropy (" << max << ")."
              << std::endl;
#endif
  }
}

////////////////////////////////////////////////////////////////////////////////
} // namespace mgl
