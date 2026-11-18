#pragma once

namespace Raytracer {
    class Scene;

    class SceneVisitor {
    public:
        SceneVisitor() {}
        virtual ~SceneVisitor() {}
        
        virtual void visit(class SceneNode* node);
        virtual void visit(class Sphere* sphere);
        virtual void visit(class Mesh* mesh);
    };
}
