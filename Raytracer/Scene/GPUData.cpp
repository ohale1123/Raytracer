#include "GPUData.hpp"

#include "Scene.hpp"
#include "Mesh.hpp"

#include "../Application.hpp"

#include "../Renderer/Renderer.hpp"
#include "../Renderer/Shader.hpp"
#include "../Renderer/Buffer.hpp"

namespace Raytracer {
    GPUData::GPUData() : triangles(4), materials(5), bvh(6), meshes(7), spheres(8) {}
    
    void GPUData::build() {
        triangles.reset();
        materials.reset();
        bvh.reset();
        meshes.reset();
        spheres.reset();
        
        Application::get()->getScene().getRootNode()->accept(this);
        
        triangles.updateObjectCount();
        materials.updateObjectCount();
        bvh.updateObjectCount();
        meshes.updateObjectCount();
        spheres.updateObjectCount();
        
        if (textures.size() > 0) Application::get()->getScene().getActiveShader()->rebindTextures((Texture**)textures.data(), 9, (uint32_t)textures.size());
    }

    BVH& GPUData::getBVH(Mesh* mesh) {
        auto key = std::make_pair(mesh, mesh->getBVHDepth());
        if (bvhCache.find(key) == bvhCache.end()) {
            BVH bvh;

            MeshBounds bounds;
            
            for (auto& triangle : mesh->triangles) {
                bounds.grow(triangle);
            }
            
            BVHNode parentNode;

            parentNode.offset = 0;
            parentNode.triangleCount = (uint32_t)mesh->triangles.size();
            parentNode.bounds = bounds;
            
            bvh.push_back(parentNode);
            buildBVH(mesh, bvh, 0, mesh->getBVHDepth());
            
            return bvhCache.insert(std::make_pair(key, bvh)).first->second;
        }
        
        return bvhCache.at(key);
    }

    void GPUData::visit(SceneNode* node) {
        calculateTransformMatricies(node);
        SceneVisitor::visit(node);
    }

    void GPUData::visit(Sphere* sphere) {
        SphereData data;
        
        calculateTransformMatricies(sphere);
        
        data.transform = sphere->transform.matrix;
        data.inverseTransform = sphere->transform.matrixInverse;
        
        data.radius = sphere->radius;
        data.materialIndex = materials.getObjectCount();
        
        materials.append(&sphere->material);
        
        spheres.append(&data);
        
        SceneVisitor::visit(sphere);
    }

    void GPUData::visit(Mesh* mesh) {
        MeshData meshData;
        
        meshData.nodeOffset = bvh.getObjectCount();
        meshData.triangleOffset = triangles.getObjectCount();
        
        calculateTransformMatricies(mesh);
        
        meshData.materialIndex = materials.getObjectCount();
        meshData.transform = mesh->transform.matrix;
        meshData.inverseTransform = mesh->transform.matrixInverse;
        
        uploadBVH(mesh);
        triangles.append(mesh->triangles.data(), (uint32_t)mesh->triangles.size());
        
        materials.append(&mesh->material);
        meshes.append(&meshData);
        
        SceneVisitor::visit(mesh);
    }

    void GPUData::invalidateBVHCache() {
        bvhCache.clear();
    }

    void GPUData::uploadBVH(Mesh* mesh) {
        BVH& meshBVH = getBVH(mesh);
        bvh.append(meshBVH.data(), (uint32_t)meshBVH.size());
    }

    void GPUData::buildBVH(Mesh* mesh, BVH& meshBVH, uint32_t nodeIndex, uint32_t maxSplits, uint32_t splitNumber) {
        BVHNode& parentNode = meshBVH[nodeIndex];
        
        if (splitNumber == maxSplits || parentNode.triangleCount <= 2) {
            return;
        }
        
        BVHNode nodeA, nodeB;
        
        parentNode.index = (uint32_t)meshBVH.size();
        if (!split(mesh, parentNode, nodeA, nodeB)) return;
        
        meshBVH.push_back(nodeA);
        meshBVH.push_back(nodeB);
        
        //Reference to parent node can get invalidated by vector resize
        buildBVH(mesh, meshBVH, meshBVH[nodeIndex].index, maxSplits, splitNumber + 1);
        buildBVH(mesh, meshBVH, meshBVH[nodeIndex].index + 1, maxSplits, splitNumber + 1);
    }

    void GPUData::calculateTransformMatricies(SceneNode* node) {
        if (node->getParentNode()) {
            node->transform.matrix = node->getParentNode()->transform.matrix * node->transform.calculateMatrix();
            node->transform.matrixInverse = node->transform.calculateMatrixInverse() * node->getParentNode()->transform.matrixInverse;
        }
        else {
            node->transform.matrix = node->transform.calculateMatrix();
            node->transform.matrixInverse = node->transform.calculateMatrixInverse();
        }
    }

    bool GPUData::split(Mesh* mesh, BVHNode& parentNode, BVHNode& nodeA, BVHNode& nodeB) {
        SplitAxis splitAxis = getSplitAxis(parentNode.bounds);
        float splitPos = (parentNode.bounds.minValue[splitAxis] + parentNode.bounds.maxValue[splitAxis]) / 2;
        
        nodeA.offset = parentNode.offset;
        
        for (int i = parentNode.offset; i < parentNode.offset + parentNode.triangleCount; i++) {
            if (calculateCentre(mesh->triangles[i])[splitAxis] < splitPos) {
                nodeA.bounds.grow(mesh->triangles[i]);
                std::swap(mesh->triangles[i], mesh->triangles[nodeA.offset + nodeA.triangleCount]);
                
                ++nodeA.triangleCount;
            }
            else {
                nodeB.bounds.grow(mesh->triangles[i]);
                ++nodeB.triangleCount;
            }
        }
        
        nodeB.offset = nodeA.offset + nodeA.triangleCount;

        if (nodeA.triangleCount < 1 || nodeB.triangleCount < 1) return false;
        parentNode.triangleCount = 0;

        return true;
    }

    GPUData::SplitAxis GPUData::getSplitAxis(const MeshBounds& meshBounds) const {
        Vector3 extent = meshBounds.maxValue - meshBounds.minValue;
      
        if (extent.x > extent.y) {
            return extent.z > extent.x ? SplitAxis::ZAxis : SplitAxis::XAxis;
        }
        else {
            return extent.z > extent.y ? SplitAxis::ZAxis : SplitAxis::YAxis;
        }
    }

    Vector3 GPUData::calculateCentre(const Triangle& triangle) const {
        return (triangle.a + triangle.b + triangle.c) / 3;
    }
}
