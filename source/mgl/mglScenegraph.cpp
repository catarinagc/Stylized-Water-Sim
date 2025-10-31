
#include "./mglScenegraph.hpp"
#include <glm/glm.hpp>
#include <sstream>

namespace mgl {

    SceneNode::SceneNode() {
        this->mesh = NULL;
        this->colour = glm::vec4(1.0f,1.0f,1.0f,1.0f);
        parent = NULL;
        modelScale = glm::vec3(1.0f, 1.0f, 1.0f);
    }

    SceneNode::SceneNode(mgl::Mesh *mesh, glm::vec4 colour) {
        this->mesh = mesh;
        this->colour = colour;
        parent = NULL;
        modelScale = glm::vec3(1, 1, 1);
    }

    void SceneNode::AddChild(SceneNode* s) {
        children.push_back(s);
        s->parent = this;
    }

    SceneNode::~SceneNode(void) {
        for (unsigned int i = 0; i < children.size(); ++i) {
            delete children[i];
        }
    }

    void SceneNode::Draw() {
        if (mesh != NULL) { 
            mesh->draw();
        }
    }

    void SceneNode::Update() {
        if (parent) { // This node has a parent ...
            worldTransform = parent->worldTransform * transform;
        }
        else { // Root node , world transform is local transform !
            worldTransform = transform;
        }
        for (std::vector<SceneNode* >::iterator i = children.begin(); i != children.end(); ++i) {
            (*i)->Update();
        }
    }
}