#include "SceneVisitor.hpp"

#include "Scene.hpp"
#include "Mesh.hpp"

namespace Raytracer {
    void SceneVisitor::visit(SceneNode* node) {
        for (auto& childNode : *node) if (childNode) childNode->accept(this);
    }

    void SceneVisitor::visit(Sphere* sphere) {
        for (auto& childNode : *sphere) if (childNode) childNode->accept(this);
    }

    void SceneVisitor::visit(Mesh* mesh) {
        for (auto& childNode : *mesh) if (childNode) childNode->accept(this);
    }
}
