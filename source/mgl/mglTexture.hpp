////////////////////////////////////////////////////////////////////////////////
//
// Textures
//
// Copyright (c) 2022-24 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#ifndef MGL_TEXTURE_HPP
#define MGL_TEXTURE_HPP

#include <string>
#include <vector>

#include "./mglSampler.hpp"
#include "./mglShader.hpp"
#include <glm/glm.hpp>
#include <functional>
#include <glm/gtc/matrix_transform.hpp>
#include <sstream>

namespace mgl {

class Texture;
class TextureCubeMap;
class TextureNormalMap;
class DynamicTextureCubeMap;
struct TextureInfo;

//////////////////////////////////////////////////////////////////////// TEXTURE

class Texture {
protected:
  GLuint id;

public:
  Texture();
  virtual ~Texture();
  virtual void bind() = 0;
  virtual void unbind() = 0;
};

//////////////////////////////////////////////////////////////////// TextureInfo

struct TextureInfo {
  GLenum unit;                // GL_TEXTUREi
  GLuint index;               // sampler index in shader
  std::string uniform;        // uniform name in shader
  Texture *texture = nullptr; // Texture (engine object)
  Sampler *sampler = nullptr; // Sampler (engine object)

  TextureInfo(GLenum textureunit, GLuint index, const std::string &uniform,
              Texture *texture, Sampler *sampler);
  void updateShader(ShaderProgram *shader);
};

//////////////////////////////////////////////////////////////////////// CUBEMAP

class TextureCubeMap : public Texture {
public:
  void bind() override;
  void unbind() override;
  void loadCubeMap(const std::string &prefix, const std::string &suffix);
};

class TextureNormalMap : public Texture {
public:
    void bind() override;
    void unbind() override;
    void loadNormalMap(const std::string& name);
};

class DynamicTextureCubeMap : public Texture {
protected:
    GLuint framebuffer, depthBuffer;
    glm::mat4 captureViews[6];
public:
    void bind() override;
    void unbind() override;
    void setupCaptureViews(const glm::vec3& position);
    void initializeDynamicCubemap(int resolution);
    void renderDynamicCubemap(const glm::vec3& position, float ratio,int resolution, std::function<void(const glm::mat4&, const glm::mat4&)> renderScene);
    void saveFaceToPNG(GLuint cubemap, GLenum face, int resolution, const std::string& filename);
};

////////////////////////////////////////////////////////////////////////////////
} // namespace mgl

#endif /* MGL_TEXTURE_HPP */
