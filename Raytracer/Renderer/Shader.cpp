#include "Shader.hpp"

#include "../Application.hpp"

#include "Buffer.hpp"
#include "Texture.hpp"

#include <vulkan/vk_enum_string_helper.h>

#include <iostream>
#include <fstream>

namespace Raytracer {
    ShaderLayout::~ShaderLayout() {
        if (layout) vkDestroyDescriptorSetLayout(Application::get()->getRenderContext().getDevice(), layout, nullptr);
    }

    void ShaderLayout::rebindBuffer(Buffer* buffer, uint32_t binding) {
        auto& value = getBinding(binding) = ResourceData { getDescriptorType(buffer), (void*)buffer, 1 };
        updateDescriptorSet(binding, value);
    }

    void ShaderLayout::rebindTexture(Texture* texture, uint32_t binding) {
        auto& value = getBinding(binding) = ResourceData { getDescriptorType(texture), (void*)texture, 1 };
        updateDescriptorSet(binding, value);
    }

    void ShaderLayout::rebindBuffers(Buffer** buffers, uint32_t binding, size_t arraySize) {
        auto& value = arraySize == 1 ? getBinding(binding) = ResourceData { getDescriptorType(*buffers), (void*)*buffers, arraySize } : getBinding(binding) = ResourceData { getDescriptorType(*buffers), (void*)buffers, arraySize };
        updateDescriptorSet(binding, value);
    }

    void ShaderLayout::rebindTextures(Texture** textures, uint32_t binding, size_t arraySize) {
        auto& value = arraySize == 1 ? getBinding(binding) = ResourceData { getDescriptorType(*textures), (void*)*textures, arraySize } : getBinding(binding) = ResourceData { getDescriptorType(*textures), (void*)textures, arraySize };
        updateDescriptorSet(binding, value);
    }

    void ShaderLayout::updateDescriptorSet(uint32_t binding, const ResourceData& data) {
        switch (data.type) {
            case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
            case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER: {
                VkDescriptorBufferInfo bufferInfos[data.arraySize];
                
                if (data.arraySize > 1) {
                    auto buffers = (Buffer**)data.data;
                    
                    for (size_t i = 0; i < data.arraySize; i++) {
                        Buffer* ptr = buffers[i];
                        
                        if (!ptr) {
                            throw std::runtime_error("Invalid pointer to buffer");
                        }
                        
                        bufferInfos[i].range = ptr->getSize();
                        bufferInfos[i].offset = 0;
                        bufferInfos[i].buffer = ptr->getInternalBuffer();
                    }
                }
                else {
                    auto buffer = (Buffer*)data.data;
                    
                    bufferInfos[0].range = buffer->getSize();
                    bufferInfos[0].offset = 0;
                    bufferInfos[0].buffer = buffer->getInternalBuffer();
                }
                    
                VkWriteDescriptorSet descriptorSetWrite{};
                
                descriptorSetWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                
                descriptorSetWrite.descriptorType = data.type;
                descriptorSetWrite.descriptorCount = (uint32_t)data.arraySize;
                descriptorSetWrite.dstBinding = binding;
                descriptorSetWrite.dstArrayElement = 0;
                descriptorSetWrite.pBufferInfo = bufferInfos;
                descriptorSetWrite.dstSet = descriptorSet;
                
                vkUpdateDescriptorSets(Application::get()->getRenderContext().getDevice(), 1, &descriptorSetWrite, 0, nullptr);
                break;
            }
            case VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
            case VK_DESCRIPTOR_TYPE_STORAGE_IMAGE: {
                VkDescriptorImageInfo imageInfos[data.arraySize];
                
                if (data.arraySize > 1) {
                    auto textures = (Texture**)data.data;
                    
                    for (size_t i = 0; i < data.arraySize; i++) {
                        Texture* ptr = textures[i];
                        
                        if (!ptr) {
                            throw std::runtime_error("Invalid pointer to texture");
                        }
                        
                        imageInfos[i].imageView = ptr->getImageView();
                        imageInfos[i].sampler = ptr->getImageSampler();
                        imageInfos[i].imageLayout = VK_IMAGE_LAYOUT_GENERAL;
                    }
                }
                else {
                    auto texture = (Texture*)data.data;
                    
                    imageInfos[0].imageView = texture->getImageView();
                    imageInfos[0].sampler = texture->getImageSampler();
                    imageInfos[0].imageLayout = VK_IMAGE_LAYOUT_GENERAL;
                }
                
                VkWriteDescriptorSet descriptorSetWrite{};
                
                descriptorSetWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                
                descriptorSetWrite.descriptorType = data.type;
                descriptorSetWrite.descriptorCount = (uint32_t)data.arraySize;
                descriptorSetWrite.dstBinding = binding;
                descriptorSetWrite.dstArrayElement = 0;
                descriptorSetWrite.pImageInfo = imageInfos;
                descriptorSetWrite.dstSet = descriptorSet;
                
                vkUpdateDescriptorSets(Application::get()->getRenderContext().getDevice(), 1, &descriptorSetWrite, 0, nullptr);
                break;
            }
            default:
                break;
        }
    }

    void ShaderLayout::build() {
        if (bindings.size() > 0) {
            createDescriptorLayout();
            descriptorSet = Application::get()->getRenderContext().getDescriptorAllocator()->createSet(layout);
        }
    }

    void ShaderLayout::addBinding(const ResourceData& value, uint32_t binding) {
        if (bindings.find(binding) == bindings.end()) {
            bindings.insert(std::make_pair(binding, value));
            return;
        }
        
        throw std::runtime_error("A resource has already been bound to that location");
    }

    void ShaderLayout::createDescriptorLayout() {
        std::vector<VkDescriptorSetLayoutBinding> descriptorBindings(bindings.size());
        std::vector<VkDescriptorBindingFlags> descriptorFlags(bindings.size());
        
        int i = 0;
        
        for (auto& binding : bindings) {
            descriptorBindings[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
            descriptorBindings[i].binding = binding.first;
            descriptorBindings[i].descriptorType = binding.second.type;
            descriptorBindings[i].descriptorCount = (uint32_t)binding.second.arraySize;
            
            descriptorFlags[i] = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;
            
            ++i;
        }
        
        VkDescriptorSetLayoutBindingFlagsCreateInfo flags{};
        
        flags.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
        flags.pBindingFlags = descriptorFlags.data();
        flags.bindingCount = (uint32_t)descriptorFlags.size();
        
        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
        layoutInfo.bindingCount = (uint32_t)bindings.size();
        layoutInfo.pBindings = descriptorBindings.data();
        layoutInfo.pNext = &flags;
        
        CHECK_RESULT(vkCreateDescriptorSetLayout(Application::get()->getRenderContext().getDevice(), &layoutInfo, nullptr, &layout), "Failed to create a descriptor set layout");
    }

    VkDescriptorType ShaderLayout::getDescriptorType(Buffer* buffer) {
        if ((buffer->getUsageFlags() & VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT) == VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT) {
            return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        }
        else if ((buffer->getUsageFlags() & VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) == VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) {
            return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        }
        else {
            throw std::runtime_error("Buffers bound to the shader must either be a storage or uniform buffer");
        }
    }

    VkDescriptorType ShaderLayout::getDescriptorType(Texture* texture) {
        if ((texture->getUsageFlags() & VK_IMAGE_USAGE_STORAGE_BIT) == VK_IMAGE_USAGE_STORAGE_BIT) {
            return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        }
        else if ((texture->getUsageFlags() & VK_IMAGE_USAGE_SAMPLED_BIT) == VK_IMAGE_USAGE_SAMPLED_BIT) {
            return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        }
        else {
            throw std::runtime_error("Images bound to the shader must either be sampled");
        }
    }

    Shader::Shader(std::unique_ptr<ShaderLayout> layout, const std::string& shaderPath) : layout(std::move(layout)) {
        
        auto bytecode = loadBytecode(shaderPath);
        shaderModule = createShaderModule(bytecode);
        
        //Otherwise it refers to the invalid unique_ptr
        this->layout->build();
        
        if (this->layout->getBindings().size() > 0) {
            descriptorSet = this->layout->getDescriptorSet();
            createPipeline();
            updateDescriptorSet();
        }
        else {
            createPipeline();
        }
    }

    Shader::~Shader() {
        vkDestroyShaderModule(Application::get()->getRenderContext().getDevice(), shaderModule, nullptr);

        vkDestroyPipelineLayout(Application::get()->getRenderContext().getDevice(), pipelineLayout, nullptr);
        vkDestroyPipeline(Application::get()->getRenderContext().getDevice(), pipeline, nullptr);
    }

    void Shader::updateDescriptorSet() {
        for (auto& binding : layout->getBindings()) {
            if (binding.second.data) layout->updateDescriptorSet(binding.first, binding.second);
        }
    }

    void Shader::createPipeline() {
        VkPipelineLayoutCreateInfo layoutInfo{};
        
        layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        
        VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
        
        if (layout->getDescriptorSet()) {
            descriptorSetLayout = layout->getDescriptorSetLayout();
            
            layoutInfo.setLayoutCount = 1;
            layoutInfo.pSetLayouts = &descriptorSetLayout;
        }
        
        CHECK_RESULT(vkCreatePipelineLayout(Application::get()->getRenderContext().getDevice(), &layoutInfo, nullptr, &pipelineLayout), "Couldn't create a pipeline layout");
        
        VkPipelineShaderStageCreateInfo shaderStageInfo{};
        
        shaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        shaderStageInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        shaderStageInfo.module = shaderModule;
        shaderStageInfo.pName = "main";
        
        VkComputePipelineCreateInfo pipelineInfo{};
        
        pipelineInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
        pipelineInfo.layout = pipelineLayout;
        pipelineInfo.stage = shaderStageInfo;
        
        CHECK_RESULT(vkCreateComputePipelines(Application::get()->getRenderContext().getDevice(), nullptr, 1, &pipelineInfo, nullptr, &pipeline), "Failed to create a graphics pipeline");
    }

    std::vector<char> Shader::loadBytecode(const std::string& filepath) {
        //Although shaders can be compiled here, there is no point and its faster to just load a compiled version
        std::ifstream inputFile(filepath, std::ios::binary);
        
        return std::vector<char> (
            (std::istreambuf_iterator<char>(inputFile)),
            (std::istreambuf_iterator<char>())
        );
    }

    VkShaderModule Shader::createShaderModule(const std::vector<char>& bytecode) {
        VkShaderModuleCreateInfo shaderModuleInfo{};
        
        shaderModuleInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        shaderModuleInfo.codeSize = bytecode.size();
        shaderModuleInfo.pCode = (uint32_t*)bytecode.data();
        
        VkShaderModule shaderModule;
        
        CHECK_RESULT(vkCreateShaderModule(Application::get()->getRenderContext().getDevice(), &shaderModuleInfo, nullptr, &shaderModule), "Failed to create the shader module");
        
        return shaderModule;
    }
}
