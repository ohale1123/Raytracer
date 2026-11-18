#pragma once

#include "DynamicBuffer.hpp"
#include "SceneVisitor.hpp"

#include "Mesh.hpp"

#include <memory>

namespace Raytracer {
    class Renderer;
    class Buffer;

    struct alignas(16) BVHNode {
        uint32_t index = 0;
        
        uint32_t offset = 0;
        uint32_t triangleCount = 0;
        
        MeshBounds bounds;
    };

    //Used to hash an std::pair since std::unordered_map doesn't have a std::pair hash by default
    struct PairHash {
        //Based on hash combine function from the boost c++ library
        size_t operator()(const std::pair<Mesh*, uint32_t>& key) const {
            auto hash1 = std::hash<Mesh*>{}(key.first);
            auto hash2 = std::hash<uint32_t>{}(key.second);
            
            return hash1 ^ (hash2 + 0x9e3779b9 + (hash1<<6) + (hash1>>2));
        }
    };

    typedef std::vector<BVHNode> BVH;
    
    class GPUData : public SceneVisitor {
    public:
        GPUData();
        
        void build();
        
        BVH& getBVH(Mesh* mesh);
        
        virtual void visit(class SceneNode* node) override;
        virtual void visit(class Sphere* sphere) override;
        virtual void visit(class Mesh* mesh) override;
        
        void invalidateBVHCache();
        
        DynamicBuffer<Triangle>& getTriangles() { return triangles; }
        const DynamicBuffer<Triangle>& getTriangles() const { return triangles; }
        
        DynamicBuffer<Material>& getMaterials() { return materials; }
        const DynamicBuffer<Material>& getMaterials() const { return materials; }
        
        DynamicBuffer<BVHNode>& getBVHBuffer() { return bvh; }
        const DynamicBuffer<BVHNode>& getBVHBuffer() const { return bvh; }
        
        DynamicBuffer<MeshData>& getMeshes() { return meshes; }
        const DynamicBuffer<MeshData>& getMeshes() const { return meshes; }
        
        DynamicBuffer<SphereData>& getSpheres() { return spheres; }
        const DynamicBuffer<SphereData>& getSpheres() const { return spheres; }
        
        std::vector<Texture2D*>& getTextures() { return textures; }
        const std::vector<Texture2D*>& getTextures() const { return textures; }
        
    private:
        void uploadBVH(Mesh* mesh);
        void buildBVH(Mesh* mesh, BVH& meshBVH, uint32_t nodeIndex, uint32_t maxSplits, uint32_t splitNumber = 1);
        
        void calculateTransformMatricies(SceneNode* node);
        
        enum SplitAxis {
            XAxis = 0,
            YAxis = 1,
            ZAxis = 2
        };
        
        SplitAxis getSplitAxis(const MeshBounds& bounds) const;
        bool split(Mesh* mesh, BVHNode& parentNode, BVHNode& nodeA, BVHNode& nodeB);
        
        Vector3 calculateCentre(const Triangle& triangle) const;
        
        DynamicBuffer<Triangle> triangles;
        DynamicBuffer<Material> materials;
        DynamicBuffer<BVHNode> bvh;
        DynamicBuffer<MeshData> meshes;
        DynamicBuffer<SphereData> spheres;
        
        std::vector<Texture2D*> textures;
        
        std::unordered_map<std::pair<Mesh*, uint32_t>, BVH, PairHash> bvhCache;
    };
}
