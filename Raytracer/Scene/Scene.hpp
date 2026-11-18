#pragma once

#include "Camera.hpp"

#include "SceneVisitor.hpp"
#include "../Maths/Transform.hpp"
#include "Material.hpp"

#include "../Renderer/CommandBuffer.hpp"

#include <vector>
#include <unordered_map>
#include <string>

#include <functional>

#include <fstream>
#include <random>

namespace Raytracer {
    class Renderer;
    class Shader;
    class Buffer;
    class Texture2D;

    class GPUData;
    class Scene;

    struct RaytracingParameters {
        uint32_t renderedFrames;
        uint32_t bounces;
        uint32_t raysPerPixel;
        uint32_t rngSeed;
        iVector2 viewportSize{1, 1};
    };

    class SceneManager {
    public:
        SceneManager() : writer(fileOut) {}
        
        bool load(const std::string& filepath);
        bool save(const std::string& filepath);
        
        void recover() { fileIn.close(); }
        
    private:
        class SceneWriter : public SceneVisitor {
        public:
            SceneWriter(std::ofstream& file) : file(file) {}
            
            virtual void visit(class SceneNode* node) override;
            virtual void visit(class Mesh* mesh) override;
            virtual void visit(class Sphere* sphere) override;
            
            template<typename T>
            void writeNumericalAttribute(const std::string& key, const T& value) { return writeAttribute(key, std::to_string(value)); }
            
            void writeAttribute(const std::string& key, const std::string& value);
            
            template<typename T>
            void write(const T& value) { return write(std::to_string(value)); }
            
            void write(const std::string& value);
            void writeVector(const std::string& key, const Vector3& value);
            
            void beginList(const std::string& key);
            void endList();
            
        private:
            std::string indent;
            std::ofstream& file;
        } writer;
        
        void parseScene();
        void parseList(void* data, const std::function<void(SceneManager*, const std::string&, void*)>& fn);
        
        void parseVector(Vector3& vector);
        
        void parseNode(SceneNode* node);
        void parseMesh(Mesh* mesh);
        void parseSphere(SceneNode* node);
        
        void parseTransform(Transform* transform);
        void parseMaterial(Material* material);
        
        void parseChildNodes(SceneNode* node);
        
        std::string parseKey();
        
        std::string nextToken();
        
        std::ifstream fileIn;
        std::ofstream fileOut;
        
        std::string token;
    };

    class SceneNode {
    public:
        SceneNode() = default;
        SceneNode(const Transform& transform) : transform(transform) {}
        
        virtual void accept(SceneVisitor* visitor) { visitor->visit(this); }
        
        SceneNode* getNode(uint32_t index) { return children[index].get(); }
        const SceneNode* getNode(uint32_t index) const { return children[index].get(); }
        
        SceneNode* getParentNode() { return parentNode; }
        const SceneNode* getParentNode() const { return parentNode; }
        
        uint32_t getChildNodeIndex() const { return childNodeIndex; }
        
        void addChildNode(std::unique_ptr<SceneNode> node);
        void remove();
        
        std::vector<std::unique_ptr<SceneNode>>& getChildNodes() { return children; }
        const std::vector<std::unique_ptr<SceneNode>>& getChildNodes() const { return children; }
        
        std::vector<std::unique_ptr<SceneNode>>::iterator begin() { return children.begin(); }
        std::vector<std::unique_ptr<SceneNode>>::const_iterator begin() const { return children.begin(); }
        
        std::vector<std::unique_ptr<SceneNode>>::iterator end() { return children.end(); }
        std::vector<std::unique_ptr<SceneNode>>::const_iterator end() const { return children.end(); }
        
        Transform transform;
        
    protected:
        SceneNode* parentNode = nullptr;
        std::vector<std::unique_ptr<SceneNode>> children;
        
        uint32_t childNodeIndex = 0;
    };

    //Scenes are based on a graph like structure
    class Scene {
    public:
        Scene();
        
        SceneNode* getRootNode() { return rootNode.get(); }
        const SceneNode* getRootNode() const { return rootNode.get(); }
        
        void setRootNode(std::unique_ptr<SceneNode> node) { rootNode = std::move(node); }
        
        void update();
        void setActiveShader(std::unique_ptr<Shader> currentShader);
        
        Shader* getActiveShader() { return shader.get(); }
        const Shader* getActiveShader() const { return shader.get(); }
        
        Texture2D* getCurrentFrame() { return currentFrame.get(); }
        const Texture2D* getCurrentFrame() const { return currentFrame.get(); }
        
        Texture2D* getPreviousFrame() { return previousFrame.get(); }
        const Texture2D* getPreviousFrame() const { return previousFrame.get(); }
        
        GPUData* getGPUData() { return gpuData.get(); }
        const GPUData* getGPUData() const { return gpuData.get(); }
        
        void setCameraMoved() { movedCamera = true; }
        void setUpdated() { updatedScene = true; }
        
        bool resizeFrame(uint32_t width, uint32_t height);
        
        Camera camera;
        
    private:
        std::unique_ptr<SceneNode> rootNode;
        std::unique_ptr<GPUData> gpuData; //Stops circular includes
        
        std::random_device device;
        std::mt19937 rng;
        std::uniform_int_distribution<> generator;
        
        std::unique_ptr<Shader> shader;
        
        std::unique_ptr<Texture2D> currentFrame;
        std::unique_ptr<Texture2D> previousFrame;
        
        std::unique_ptr<Buffer> parameters;
        std::unique_ptr<Buffer> cameraBuffer;
        
        bool movedCamera = false;
        bool updatedScene = true;
    };
}
