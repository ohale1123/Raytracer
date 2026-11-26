#include "Scene.hpp"

#include "GPUData.hpp"

#include "../Renderer/RenderContext.hpp"
#include "../Renderer/Renderer.hpp"

#include "../Renderer/Buffer.hpp"
#include "../Renderer/Texture.hpp"
#include "../Renderer/Framebuffer.hpp"

#include "../Renderer/Shader.hpp"

#include "../Application.hpp"

#include "stb_image.h"
#include "stb_image_write.h"

#include <filesystem>
#include <iostream>

namespace Raytracer {
    void SceneNode::addChildNode(std::unique_ptr<SceneNode> node) {
        node->childNodeIndex = (uint32_t)children.size();
        node->parentNode = this;
        children.push_back(std::move(node));
    }

    void SceneNode::remove() {
        if (parentNode) {
            parentNode->getChildNodes()[childNodeIndex] = nullptr; //Deletes unique_ptr
        }
    }

    bool SceneManager::load(const std::string& filepath) {
        fileIn.open(filepath);
        if (!fileIn.is_open()) return false;
        
        if (Application::get()->getScene().getRootNode()->getChildNodes().size() > 0) Application::get()->getScene().getRootNode()->getChildNodes().clear();
        Application::get()->getScene().getGPUData()->invalidateBVHCache();
        
        Application::get()->getScene().setUpdated();
        
        parseScene();
        
        fileIn.close();
        return true;
    }

    bool SceneManager::save(const std::string& filepath) {
        fileOut.open(filepath);
        if (!fileOut.is_open()) return false;
        
        Application::get()->getScene().getRootNode()->accept(&writer);
        
        fileOut.close();
        return true;
    }

    void SceneManager::parseScene() {
        nextToken();
        auto key = parseKey();

        if (key == "sceneNode") {
            parseNode(Application::get()->getScene().getRootNode());
        }
        else if (key == "mesh") {
            parseMesh((Mesh*)Application::get()->getScene().getRootNode());
        }
        else if (key == "sphere") {
            parseSphere(Application::get()->getScene().getRootNode());
        }
        
        if (token != "}") {
            throw std::runtime_error("Invalid scene - Expected '}'");
        }
    }

    void SceneManager::parseList(void* data, const std::function<void(SceneManager*, const std::string&, void*)>& fn) {
        if (token != "{") {
            throw std::runtime_error("Invalid scene - Expected '{'");
        }
        
        if (nextToken() == "}") {
            nextToken();
            return;
        }
        
        while (true) {
            fn(this, parseKey(), data);
            if (token == "}") break;
        }
        
        nextToken();
    }

    void SceneManager::parseVector(Vector3& vector) {
        if (token != "(") {
            throw std::runtime_error("Invalid scene - Expected '('");
        }
        
        vector.x = std::stod(nextToken());
        if (nextToken() != ",") {
            throw std::runtime_error("Invalid scene - Expected ','");
        }
        
        vector.y = std::stod(nextToken());
        if (nextToken() != ",") {
            throw std::runtime_error("Invalid scene - Expected ','");
        }
        
        vector.z = std::stod(nextToken());
        if (nextToken() != ")") {
            throw std::runtime_error("Invalid scene - Expected ')'");
        }
        
        nextToken();
    }

    void SceneManager::parseNode(SceneNode* node) {
        parseList(node, [](SceneManager* self, const std::string& key, void* data) {
            if (key == "transform") {
                self->parseTransform(&((SceneNode*)data)->transform);
            }
            else if (key == "childNodes") {
                self->parseChildNodes((SceneNode*)data);
            }
            else {
                throw std::runtime_error("Invalid scene - Invalid key '" + key + '\'');
            }
        });
    }

    void SceneManager::parseMesh(Mesh* mesh) {
        parseList(mesh, [](SceneManager* self, const std::string& key, void* data) {
            Mesh* mesh = (Mesh*)data;
            if (key == "transform") {
                self->parseTransform(&mesh->transform);
            }
            else if (key == "triangles") {
                if (self->token.size() < 2) {
                    throw std::runtime_error("Invalid scene - Invalid obj filepath '" + self->token + "'");
                }
                
                Mesh::read(mesh, self->token.substr(1, self->token.size() - 2));
                self->nextToken();
            }
            else if (key == "material") {
                self->parseMaterial(&mesh->material);
            }
            else if (key == "bvhDepth") {
                uint32_t depth = (uint32_t)std::stoul(self->token);
                if (depth > 32) {
                    throw std::runtime_error("Invalid scene - Invalid bvh depth of " + std::to_string(depth) + " (must be <= 32)");
                }
                
                mesh->setBVHDepth(depth);
                self->nextToken();
            }
            else if (key == "childNodes") {
                self->parseChildNodes(mesh);
            }
            else {
                throw std::runtime_error("Invalid scene - Invalid key '" + key + '\'');
            }
        });
        
        //No saved bvh depth
        if (mesh->getBVHDepth() < 1) {
            mesh->calculateBVHDepth();
        }
    }

    void SceneManager::parseSphere(SceneNode* node) {
        parseList(node, [](SceneManager* self, const std::string& key, void* node) {
            Sphere* sphere = (Sphere*)node;
            if (key == "transform") {
                self->parseTransform(&sphere->transform);
            }
            else if (key == "radius") {
                sphere->radius = std::stod(self->token);
                self->nextToken();
            }
            else if (key == "material") {
                self->parseMaterial(&sphere->material);
            }
            else if (key == "childNodes") {
                self->parseChildNodes(sphere);
            }
            else {
                throw std::runtime_error("Invalid scene - Invalid key '" + key + '\'');
            }
        });
    }

    void SceneManager::parseTransform(Transform* transform) {
        parseList(transform, [](SceneManager* self, const std::string& key, void* data) {
            Transform* transform = (Transform*)data;
            if (key == "position") {
                self->parseVector(transform->position);
            }
            else if (key == "rotation") {
                self->parseVector(transform->rotation);
            }
            else if (key == "scale") {
                self->parseVector(transform->scale);
            }
            else {
                throw std::runtime_error("Invalid scene - Invalid key '" + key + '\'');
            }
        });
    }

    void SceneManager::parseMaterial(Material* material) {
        parseList(material, [](SceneManager* self, const std::string& key, void* data) {
            Material* material = (Material*)data;
            if (key == "colour") {
                self->parseVector(material->colour);
            }
            else if (key == "emissiveColour") {
                self->parseVector(material->emissiveColour);
            }
            else if (key == "specularColour") {
                self->parseVector(material->specularColour);
            }
            else if (key == "luminosity") {
                material->luminosity = std::stod(self->token);
                self->nextToken();
            }
            else if (key == "roughness") {
                material->roughness = std::stod(self->token);
                self->nextToken();
            }
            else if (key == "specularProbability") {
                material->specularProbability = std::stod(self->token);
                self->nextToken();
            }
            else if (key == "texture") {
                if (self->token.size() < 2) {
                    throw std::runtime_error("Invalid scene - Invalid texture filepath '" + self->token + "'");
                }
                
                material->loadTexture(self->token.substr(1, self->token.size() - 2));
                self->nextToken();
            }
            else {
                throw std::runtime_error("Invalid scene - Invalid key '" + key + '\'');
            }
        });
    }

    void SceneManager::parseChildNodes(SceneNode* node) {
        parseList(node, [](SceneManager* self, const std::string& key, void* data) {
            SceneNode* node = (SceneNode*)data;
            if (key == "sceneNode") {
                auto node_ = std::make_unique<SceneNode>();
                auto ptr = node_.get();
                
                node->addChildNode(std::move(node_));
                self->parseNode(ptr);
            }
            else if (key == "mesh") {
                auto node_ = std::make_unique<Mesh>();
                auto ptr = node_.get();
                
                node->addChildNode(std::move(node_));
                self->parseMesh(ptr);
            }
            else if (key == "sphere") {
                auto node_ = std::make_unique<Sphere>();
                auto ptr = node_.get();
                
                node->addChildNode(std::move(node_));
                self->parseSphere(ptr);
            }
            else {
                throw std::runtime_error("Invalid scene - Invalid key '" + key + '\'');
            }
        });
    }

    std::string SceneManager::parseKey() {
        auto key = token;
        
        if (nextToken() != ":") {
            throw std::runtime_error("Invalid scene - Expected ':'");
        }
        
        nextToken();
        
        return key;
    }

    std::string SceneManager::nextToken() {
        char c = fileIn.get();
        while (std::isspace(c)) c = fileIn.get();
        
        if (c == EOF) {
            return "";
        }
        else if (std::isalpha(c) || c == '_') {
            token = c;
            while(std::isalnum(fileIn.peek()) || fileIn.peek() == '_') {
                token += fileIn.get();
            }
            
            return token;
        }
        else if (std::isdigit(c) || c == '-') {
            token = c;
            while(std::isdigit(fileIn.peek()) || fileIn.peek() == '.') {
                token += fileIn.get();
            }
            
            return token;
        }
        else if (c == '"') {
            token = c;
            while (fileIn.peek() != '"') {
                token += fileIn.get();
            }
            
            token += (char)fileIn.get();
            return token;
        }
        
        token = c;
        return token;
    }

    void SceneManager::SceneWriter::visit(SceneNode* node) {
        beginList("sceneNode");
        
        beginList("transform");
        
        writeVector("position", node->transform.position);
        writeVector("rotation", node->transform.rotation);
        writeVector("scale", node->transform.scale);
        
        endList();
        
        beginList("childNodes");
        SceneVisitor::visit(node);
        endList();
        endList();
    }

    void SceneManager::SceneWriter::visit(Mesh* mesh) {
        beginList("mesh");
        
        beginList("transform");
        
        writeVector("position", mesh->transform.position);
        writeVector("rotation", mesh->transform.rotation);
        writeVector("scale", mesh->transform.scale);
        
        endList();
        
        writeAttribute("triangles", "\"" + mesh->getFilePath() + "\"");
        
        beginList("material");
        
        writeVector("colour", mesh->material.colour);
        writeVector("emissiveColour", mesh->material.emissiveColour);
        writeVector("specularColour", mesh->material.specularColour);
        writeNumericalAttribute("luminosity", mesh->material.luminosity);
        writeNumericalAttribute("roughness", mesh->material.roughness);
        writeNumericalAttribute("specularProbability", mesh->material.specularProbability);
        if (mesh->material.textureIndex > -1) writeAttribute("texture", "\"" + Material::getFilename(mesh->material.textureIndex) + "\"");
        
        endList();
        
        writeAttribute("bvhDepth", std::to_string(mesh->getBVHDepth()));
        
        beginList("childNodes");
        SceneVisitor::visit(mesh);
        endList();
        
        endList();
    }

    void SceneManager::SceneWriter::visit(Sphere* sphere) {
        beginList("sphere");
        
        beginList("transform");
        
        writeVector("position", sphere->transform.position);
        writeVector("rotation", sphere->transform.rotation);
        writeVector("scale", sphere->transform.scale);
        
        endList();
        
        writeNumericalAttribute("radius", sphere->radius);
        
        beginList("material");
        
        writeVector("colour", sphere->material.colour);
        writeVector("emissiveColour", sphere->material.emissiveColour);
        writeVector("specularColour", sphere->material.specularColour);
        writeNumericalAttribute("luminosity", sphere->material.luminosity);
        writeNumericalAttribute("roughness", sphere->material.roughness);
        writeNumericalAttribute("specularProbability", sphere->material.specularProbability);
        if (sphere->material.textureIndex > -1) writeAttribute("texture", "\"" + Material::getFilename(sphere->material.textureIndex) + "\"");
        
        endList();
        
        beginList("childNodes");
        SceneVisitor::visit(sphere);
        endList();
        
        endList();
    }

    void SceneManager::SceneWriter::writeAttribute(const std::string& key, const std::string& value) {
        file << indent << key << ": " << value << std::endl;
    }

    void SceneManager::SceneWriter::write(const std::string& value) {
        file << indent << value << std::endl;
    }

    void SceneManager::SceneWriter::writeVector(const std::string& key, const Vector3& value) {
        file << indent << key << ": " << '(' << value.x << ", " << value.y << ", " << value.z << ')' << std::endl;
    }

    void SceneManager::SceneWriter::beginList(const std::string& key) {
        file << indent << key << ": {" << std::endl;
        indent += ' ';
    }

    void SceneManager::SceneWriter::endList() {
        indent.erase(indent.end() - 1);
        file << indent << "}" << std::endl;
    }

    Scene::Scene() : gpuData(std::make_unique<GPUData>()), rng(device()), generator(1, 1000000) {
        rootNode = std::make_unique<SceneNode>();
        
        parameters = std::make_unique<Buffer>(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, sizeof(RaytracingParameters));
        cameraBuffer = std::make_unique<Buffer>(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, sizeof(CameraData));

        currentFrame = std::make_unique<Texture2D>(VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, Application::get()->getRenderer().getWidth(), Application::get()->getRenderer().getHeight(), 4);
        previousFrame = std::make_unique<Texture2D>(VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, Application::get()->getRenderer().getWidth(), Application::get()->getRenderer().getHeight(), 4);
        
        currentFrame->transitionLayout(VK_IMAGE_LAYOUT_GENERAL, 0, 0);
        previousFrame->transitionLayout(VK_IMAGE_LAYOUT_GENERAL, 0, 0);
        
        std::unique_ptr<ShaderLayout> layout = std::make_unique<ShaderLayout>();
        
        layout->addTexture(currentFrame.get(), 0);
        layout->addTexture(previousFrame.get(), 1);
        
        layout->addBuffer(parameters.get(), 2);
        layout->addBuffer(cameraBuffer.get(), 3);
        
        layout->addBuffer(gpuData->getTriangles().getBuffer(), 4);
        layout->addBuffer(gpuData->getMaterials().getBuffer(), 5);
        layout->addBuffer(gpuData->getBVHBuffer().getBuffer(), 6);
        layout->addBuffer(gpuData->getMeshes().getBuffer(), 7);
        layout->addBuffer(gpuData->getSpheres().getBuffer(), 8);
        
        Material::maxTextureCount = Application::get()->getRenderContext().getDescriptorIndexingProperties().maxPerStageDescriptorUpdateAfterBindSamplers / 4;

        layout->declareTextures(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 9, Material::maxTextureCount);
        
        shader = std::make_unique<Shader>(std::move(layout), "/Users/olliehale/Documents/Raytracer/Raytracer/Raytracer/Shaders/RaytracingShader.spv");
    }

    void Scene::setActiveShader(std::unique_ptr<Shader> currentShader) {
        shader = std::move(currentShader);
    }

    void Scene::update() {
        if (movedCamera) {
            Application::get()->parameters.renderedFrames = 0;
            camera.update();
            cameraBuffer->setData(camera.getData());
            movedCamera = false;
        }
        else if (updatedScene) {
            Application::get()->parameters.renderedFrames = 0;
            gpuData->build();
            updatedScene = false;
        }
        else {
            ++Application::get()->parameters.renderedFrames;
            Application::get()->parameters.rngSeed = generator(rng);
        }

        parameters->setData(Application::get()->parameters);
    }

    bool Scene::resizeFrame(uint32_t width, uint32_t height) {
        iVector2 frameSize = Application::get()->getRenderer().getFramebufferSize(iVector2(width, height));
        
        movedCamera = true;
        camera.setAspectRatio(iVector2(width, height));
        
        if (currentFrame->getWidth() * currentFrame->getHeight() < (frameSize.x * frameSize.y) / (Application::get()->downscaling * Application::get()->downscaling)) {
            currentFrame = std::make_unique<Texture2D>(Application::get()->getRenderer().getFramebuffer()->getImageFormat(), VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, std::ceil((float)frameSize.x / Application::get()->downscaling), std::ceil((float)frameSize.y / Application::get()->downscaling), currentFrame->getColourDepth());
            previousFrame = std::make_unique<Texture2D>(Application::get()->getRenderer().getFramebuffer()->getImageFormat(), VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, currentFrame->getWidth(), currentFrame->getHeight(), currentFrame->getColourDepth());
            
            currentFrame->transitionLayout(VK_IMAGE_LAYOUT_GENERAL, 0, 0);
            previousFrame->transitionLayout(VK_IMAGE_LAYOUT_GENERAL, 0, 0);
            
            shader->rebindTexture(currentFrame.get(), 0);
            shader->rebindTexture(previousFrame.get(), 1);
        
            return true;
        }
        
        return false;
    }
}
