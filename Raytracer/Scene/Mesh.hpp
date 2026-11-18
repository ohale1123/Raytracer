#pragma once

#include "../Maths/Matrix.hpp"
#include "Material.hpp"

#include "Scene.hpp"

#include <sstream>

namespace Raytracer {
    struct alignas(16) Triangle {
        Vector2 uvA;
        Vector2 uvB;
        Vector2 uvC;
        
        alignas(16) Vector3 a;
        alignas(16) Vector3 b;
        alignas(16) Vector3 c;
        
        alignas(16) Vector3 normalA;
        alignas(16) Vector3 normalB;
        alignas(16) Vector3 normalC;
    };

    struct MeshBounds {
        MeshBounds() : minValue(10e30), maxValue(-10e30) {}
        
        alignas(16) Vector3 minValue;
        alignas(16) Vector3 maxValue;
        
        void grow(const Triangle& triangle);
    };

    struct alignas(16) MeshData {
        Matrix4x4 transform;
        Matrix4x4 inverseTransform;
        
        uint32_t nodeOffset = 0;
        uint32_t triangleOffset = 0;
        uint32_t materialIndex = 0;
    };

    class Mesh : public SceneNode {
    public:
        Mesh() = default;
        
        static bool read(Mesh* mesh, const std::string& filepath);
        
        virtual void accept(SceneVisitor* visitor) override { visitor->visit(this); }
        
        const std::string& getFilePath() const { return objFilePath; }
        
        void setBVHDepth(uint32_t bvhDepth_) { bvhDepth = bvhDepth_; }
        uint32_t getBVHDepth() const { return bvhDepth; }
        
        uint32_t calculateBVHDepth();
        
        std::vector<Triangle> triangles;
        Material material;
        
    private:
        static void readAttribute(const std::string& contents, uint32_t& triangleCount, uint32_t& normalCount);
        
        uint32_t bvhDepth = 0;
        std::string objFilePath;
        
        friend class SceneHierarchyPanel;
    };
    
    class ObjFile {
    public:
        ObjFile(const std::string& path);
        
        bool isOpen() const { return input.is_open(); }
        const std::vector<Triangle>& getTriangles() const { return triangles; }
        
    private:
        void read();
        void readAttribute(const std::string& contents);
        
        std::array<uint32_t, 3> readValue(const std::string& value);
        
        std::vector<Triangle> triangles;
        
        std::vector<Vector3> verticies;
        std::vector<Vector3> normals;
        std::vector<Vector2> uvs;
        
        std::ifstream input;
    };

    struct alignas(16) SphereData {
        Matrix4x4 transform;
        Matrix4x4 inverseTransform;
        
        float radius;
        uint32_t materialIndex;
    };

    class Sphere : public SceneNode {
    public:
        Sphere() = default;
        Sphere(const Transform& transform, float radius, const Material& material) : SceneNode(transform), material(material), radius(radius) {}
        
        virtual void accept(SceneVisitor* visitor) override { visitor->visit(this); }
        
        float radius = 0.0f;
        Material material;
    };
}
