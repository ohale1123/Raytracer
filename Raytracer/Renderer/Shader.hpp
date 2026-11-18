#pragma once

#include <vulkan/vulkan.h>

#include <vector>
#include <string>
#include <unordered_map>

namespace Raytracer {
    class RenderContext;
    class Renderer;

    class Buffer;
    class Texture;

    struct ResourceData {
        VkDescriptorType type;
        void* data;
        
        size_t arraySize;
        
        template<typename T>
        T* getAs() { return (T*)data; }
    };

    class ShaderLayout {
    public:
        ShaderLayout() = default;
        ~ShaderLayout();
        
        void addBuffer(Buffer* buffer, uint32_t binding) { addBinding(ResourceData{ getDescriptorType(buffer), (void*)buffer, 1 }, binding); }
        void addTexture(Texture* texture, uint32_t binding) { addBinding(ResourceData{ getDescriptorType(texture), (void*)texture, 1 }, binding); }
        
        void rebindBuffer(Buffer* buffer, uint32_t binding);
        void rebindTexture(Texture* texture, uint32_t binding);
        
        void addBuffers(Buffer** buffers, uint32_t binding, size_t arraySize) { return arraySize == 1 ? addBinding(ResourceData{ getDescriptorType(*buffers), (void*)*buffers, arraySize }, binding) : addBinding(ResourceData{ getDescriptorType(*buffers), (void*)buffers, arraySize }, binding); }
        void addTextures(Texture** textures, uint32_t binding, size_t arraySize) { return arraySize == 1 ? addBinding(ResourceData{ getDescriptorType(*textures), (void*)*textures, arraySize }, binding) : addBinding(ResourceData{ getDescriptorType(*textures), (void*)textures, arraySize }, binding); }
        
        void declareBuffers(VkDescriptorType type, uint32_t binding, size_t arraySize = 1) { addBinding(ResourceData{ type, nullptr, arraySize }, binding); }
        //For consistency
        void declareTextures(VkDescriptorType type, uint32_t binding, size_t arraySize = 1) { addBinding(ResourceData{ type, nullptr, arraySize }, binding); }
        
        void rebindBuffers(Buffer** buffers, uint32_t binding, size_t arraySize);
        void rebindTextures(Texture** textures, uint32_t binding, size_t arraySize);
        
        void updateDescriptorSet(uint32_t binding, const ResourceData& data);
        
        void build();
        
        VkDescriptorSetLayout getDescriptorSetLayout() { return layout; }
        const VkDescriptorSetLayout getDescriptorSetLayout() const { return layout; }
        
        VkDescriptorSet getDescriptorSet() { return descriptorSet; }
        const VkDescriptorSet getDescriptorSet() const { return descriptorSet; }
        
        const std::unordered_map<uint32_t, ResourceData>& getBindings() const { return bindings; }
        
        ResourceData& getBinding(uint32_t binding) { return bindings.at(binding); }
        const ResourceData& getBinding(uint32_t binding) const { return bindings.at(binding); }
        
    private:
        void addBinding(const ResourceData& value, uint32_t binding);
        void createDescriptorLayout();
        
        VkDescriptorType getDescriptorType(Buffer* buffer);
        VkDescriptorType getDescriptorType(Texture* texture);
        
        std::unordered_map<uint32_t, ResourceData> bindings;
        
        VkDescriptorSetLayout layout = nullptr;
        VkDescriptorSet descriptorSet = nullptr;
        
        friend class Shader;
    };

    class Shader {
    public:
        Shader(std::unique_ptr<ShaderLayout> layout, const std::string& shaderPath);
        ~Shader();
        
        VkPipelineLayout getPipelineLayout() { return pipelineLayout; }
        const VkPipelineLayout getPipelineLayout() const { return pipelineLayout; }
        
        VkPipeline getPipeline() { return pipeline; }
        const VkPipeline getPipeline() const { return pipeline; }
        
        VkDescriptorSet getDescriptorSet() { return descriptorSet; }
        const VkDescriptorSet getDescriptorSet() const { return descriptorSet; }
        
        void rebindBuffer(Buffer* buffer, uint32_t binding) { layout->rebindBuffer(buffer, binding); }
        void rebindTexture(Texture* texture, uint32_t binding) { layout->rebindTexture(texture, binding); }
        
        void rebindBuffers(Buffer** buffers, uint32_t binding, uint32_t arraySize) { layout->rebindBuffers(buffers, binding, arraySize); }
        void rebindTextures(Texture** textures, uint32_t binding, uint32_t arraySize) { layout->rebindTextures(textures, binding, arraySize); }
        
    private:
        void updateDescriptorSet();
        void createPipeline();

        std::vector<char> loadBytecode(const std::string& filepath);
        VkShaderModule createShaderModule(const std::vector<char>& bytecode);
        
        std::unique_ptr<ShaderLayout> layout;
        
        VkShaderModule shaderModule;
        
        VkPipelineLayout pipelineLayout;
        VkPipeline pipeline;
        
        VkDescriptorSet descriptorSet;
    };
}
