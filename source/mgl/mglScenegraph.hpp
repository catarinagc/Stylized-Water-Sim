////////////////////////////////////////////////////////////////////////////////
//
// Scene Management Class
//
// Copyright (c)2022-24 by Carlos Martinho
//
////////////////////////////////////////////////////////////////////////////////

#ifndef MGL_SCENEGRAPH_HPP
#define MGL_SCENEGRAPH_HPP
#include <glm/glm.hpp>
#include "./mgl.hpp"
#include <sstream>

namespace mgl {

class SceneNode {
    private:
        SceneNode* parent;
        mgl::Mesh* mesh;
        glm::mat4x4 worldTransform;
        glm::mat4x4 transform;
        glm::vec3 modelScale;
        glm::vec4 colour;
        std::vector< SceneNode* > children;

    public:
        SceneNode();
        SceneNode(mgl::Mesh *mesh, glm::vec4 colour);
        ~SceneNode();
        void SetTransform(const glm::mat4x4& matrix) { transform = matrix; };
        glm::mat4x4& GetTransform() { return transform; };
        glm::vec4 GetColour() { return colour; };
        glm::mat4x4 GetWorldTransform() { return worldTransform; };
        void SetColour(glm::vec4 c) { colour = c; };
        glm::vec3 GetModelScale() { return modelScale; };
        void SetModelScale(glm::vec3 s) { modelScale = s; };
        mgl::Mesh *GetMesh() { return mesh; };
        void SetMesh(mgl::Mesh *m) { mesh = m; };
        void Update();
        void Draw();
        void AddChild(SceneNode *s);
        std::vector < SceneNode* >::const_iterator GetChildIteratorStart() {
            return children.begin();
        };
        std::vector < SceneNode* >::const_iterator GetChildIteratorEnd() {
            return children.end();
        };

};
////////////////////////////////////////////////////////////////////// IDrawable



////////////////////////////////////////////////////////////////////////////////
}  // namespace mgl

#endif /* MGL_SCENEGRAPH_HPP */
