////////////////////////////////////////////////////////////////////////////////
//
// Textures
//
// Copyright (c) 2022-24 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#include "./mglTexture.hpp"

#include <cassert>
#include <cstring>
#include <iostream>
#include <sstream>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"
#include "mglSampler.hpp"

namespace mgl {

//////////////////////////////////////////////////////////////////// TextureInfo

TextureInfo::TextureInfo(GLenum _unit, GLuint _index,
                         const std::string &_uniform, Texture *_texture,
                         Sampler *_sampler) {
  unit = _unit;
  uniform = _uniform;
  index = _index;
  texture = _texture;
  sampler = _sampler;
}

void TextureInfo::updateShader(ShaderProgram *shader) {
  glActiveTexture(unit);
  texture->bind();
  if (sampler)
    sampler->bind(index);
  glUniform1i(shader->Uniforms[uniform].index, index);
}

//////////////////////////////////////////////////////////////////////// Texture

Texture::Texture() : id(-1) {}

Texture::~Texture() { glDeleteTextures(1, &id); }

///////////////////////////////////////////////////////////////// TextureNormalMap

void TextureNormalMap::bind() { glBindTexture(GL_TEXTURE_2D, id); }

void TextureNormalMap::unbind() { glBindTexture(GL_TEXTURE_2D, 0); }

void TextureNormalMap::loadNormalMap(const std::string& name) {

    int width, height, channels;
    unsigned char* data = stbi_load("normalMap.jpg", &width, &height, &channels, 4); // Force 4 channels (RGBA)
    if (!data) {
        std::cerr << "Failed to load texture!" << std::endl;
        exit(EXIT_FAILURE);
    }

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    // Upload data to the GPU
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

    // Set texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);


    // Free the image memory after uploading to GPU
    stbi_image_free(data);

    // Unbind the texture
    glBindTexture(GL_TEXTURE_2D, 0);
}

/////////////////////////////////////////////////////////////////// DynamicTextureCubeMap

void DynamicTextureCubeMap::bind() { glBindTexture(GL_TEXTURE_CUBE_MAP, id); }

void DynamicTextureCubeMap::unbind() { glBindTexture(GL_TEXTURE_CUBE_MAP, 0); }

struct CubemapParams {
    const GLenum name;
    const GLint value;
};

static const CubemapParams CUBEMAP_PARAMS[] = {
    {GL_TEXTURE_MAG_FILTER, GL_LINEAR},
    {GL_TEXTURE_MIN_FILTER, GL_LINEAR},
    {GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE},
    {GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE},
    {GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE} };

void DynamicTextureCubeMap::setupCaptureViews(const glm::vec3& position) {
    captureViews[0] = glm::lookAt(position, position+ glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)); // +X
    captureViews[1] = glm::lookAt(position, position+glm::vec3(-1.0f, 0.0f, 0.0f), glm::vec3(0.0f, -1.0f, 0.0f)); // -X
    captureViews[2] = glm::lookAt(position, position+glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));  // +Y
    captureViews[3] = glm::lookAt(position, position+ glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f)); // -Y
    captureViews[4] = glm::lookAt(position, position+ glm::vec3(0.0f, 0.0f, 1.0f), glm::vec3(0.0f, -1.0f, 0.0f));  // +Z
    captureViews[5] = glm::lookAt(position, position+  glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, -1.0f, 0.0f)); // -Z
}


void DynamicTextureCubeMap::initializeDynamicCubemap(int resolution) {
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);

    for (int i = 0; i < 6; ++i) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA, resolution, resolution, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    }

    for (const auto& p : CUBEMAP_PARAMS) {
        glTexParameteri(GL_TEXTURE_CUBE_MAP, p.name, p.value);
    }

    glGenFramebuffers(1, &framebuffer);
    glGenRenderbuffers(1, &depthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, resolution, resolution);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void DynamicTextureCubeMap::renderDynamicCubemap(const glm::vec3& position,float ratio ,int resolution, std::function<void(const glm::mat4&, const glm::mat4&)> renderScene) {
    setupCaptureViews(position);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);

    for (int i = 0; i < 6; ++i) {
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, id, 0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 projection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 100.0f);
        
        renderScene(projection, captureViews[i]);

        //std::string filename = "cubemap_face_" + std::to_string(i) + ".png";
        //saveFaceToPNG(id, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, resolution, filename);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    //adicionei a linha de baixo
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

void DynamicTextureCubeMap::saveFaceToPNG(GLuint cubemap, GLenum face, int resolution, const std::string& filename) {
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemap);
    std::vector<unsigned char> pixels(resolution * resolution * 4); // 4 channels (RGBA)
    glGetTexImage(face, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    stbi_write_png(filename.c_str(), resolution, resolution, 4, pixels.data(), resolution * 4);
}

///////////////////////////////////////////////////////////////// TextureCubeMap

void TextureCubeMap::bind() {glBindTexture(GL_TEXTURE_CUBE_MAP, id); }

void TextureCubeMap::unbind() { glBindTexture(GL_TEXTURE_CUBE_MAP, 0); }


struct CubemapData {
  const char *suffix;
  const GLenum target;
};
static const CubemapData CUBEMAP_TEXTURES[] = {
    {"right", GL_TEXTURE_CUBE_MAP_POSITIVE_X},
    {"left", GL_TEXTURE_CUBE_MAP_NEGATIVE_X},
    {"top", GL_TEXTURE_CUBE_MAP_POSITIVE_Y},
    {"bottom", GL_TEXTURE_CUBE_MAP_NEGATIVE_Y},
    {"front", GL_TEXTURE_CUBE_MAP_POSITIVE_Z},
    {"back", GL_TEXTURE_CUBE_MAP_NEGATIVE_Z}};

void TextureCubeMap::loadCubeMap(const std::string &prefix,
                                 const std::string &suffix) {
  glGenTextures(1, &id);
  glBindTexture(GL_TEXTURE_CUBE_MAP, id);

  for (const auto &p : CUBEMAP_PARAMS) {
    glTexParameteri(GL_TEXTURE_CUBE_MAP, p.name, p.value);
  }

  for (const auto &t : CUBEMAP_TEXTURES) {
    std::stringstream ss;
    ss << prefix << t.suffix << suffix;
    std::string filename = ss.str();

    int width, height, channels;
    std::cout << "Loading cubemap file " << filename << "... ";

    unsigned char* image = stbi_load(filename.c_str(), &width, &height, &channels, 4); // Force RGBA
    if (image == nullptr) {
        std::cerr << "Error loading image: " << filename << std::endl;
        exit(EXIT_FAILURE);
    }

    if (image == nullptr) {
      std::cout << "error." << std::endl;
      exit(EXIT_FAILURE);
    } else {
      std::cout << "ok. " << std::endl;
    }
    glTexImage2D(t.target, 0, GL_RGBA, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, image);
    stbi_image_free(image);
  }
  glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
}

////////////////////////////////////////////////////////////////////////////////
} // namespace mgl
