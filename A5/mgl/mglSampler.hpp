////////////////////////////////////////////////////////////////////////////////
//
// Texture Sampler
//
// Copyright (c)2022-26 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#ifndef MGL_SAMPLER_HPP
#define MGL_SAMPLER_HPP

#include <GL/glew.h>

namespace mgl {

class Sampler;
class NearestSampler;
class LinearSampler;
class NearestMipmapNearestSampler;
class NearestMipmapLinearSampler;
class LinearMipmapNearestSampler;
class LinearMipmapLinearSampler;
class LinearAnisotropicSampler;
class MaxAnisotropicSampler;

////////////////////////////////////////////////////////////////////////////////

class Sampler {
protected:
  GLuint _samplerId = 0;

public:
  Sampler();
  virtual ~Sampler();

  Sampler(const Sampler &) = delete;
  Sampler &operator=(const Sampler &) = delete;
  Sampler(Sampler &&other) noexcept;
  Sampler &operator=(Sampler &&other) noexcept;

  void bind(GLuint unit) const;
  void unbind(GLuint unit) const;

  void setWrapMode(GLint wrapS, GLint wrapT, GLint wrapR = GL_REPEAT);
};

class NearestSampler : public Sampler {
public:
  NearestSampler();
};

class LinearSampler : public Sampler {
public:
  LinearSampler();
};

class NearestMipmapNearestSampler : public Sampler {
public:
  NearestMipmapNearestSampler();
};

class NearestMipmapLinearSampler : public Sampler {
public:
  NearestMipmapLinearSampler();
};

class LinearMipmapNearestSampler : public Sampler {
public:
  LinearMipmapNearestSampler();
};

class LinearMipmapLinearSampler : public Sampler {
public:
  LinearMipmapLinearSampler();
};

class LinearAnisotropicSampler : public Sampler {
public:
  LinearAnisotropicSampler(GLfloat anisotropy = 4.0f);
};

class MaxAnisotropicSampler : public Sampler {
public:
  MaxAnisotropicSampler();
};

////////////////////////////////////////////////////////////////////////////////
} // namespace mgl

#endif /* MGL_SAMPLER_HPP */
