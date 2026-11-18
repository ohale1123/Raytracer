#pragma once

#include "../Application.hpp"

#include "../Renderer/Shader.hpp"
#include "../Renderer/Buffer.hpp"

#include "Scene.hpp"

namespace Raytracer {
    template<typename T>
    class DynamicBuffer {
    public:
        DynamicBuffer(uint32_t binding) : renderer(renderer), scene(scene), binding(binding) {
            buffer = std::make_unique<Buffer>(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, 16 * sizeof(T) + 16, VMA_MEMORY_USAGE_CPU_TO_GPU, true);
        }
        
        void append(T* data, uint32_t objects = 1) {
            uint32_t size = sizeof(T) * objects;
            
            if (offset + size > buffer->getSize()) {
                resize(std::max((uint32_t)(buffer->getSize() + size), (uint32_t)(buffer->getSize() * 2 - 16)));
            }
            
            buffer->setData(data, size, offset, 0);
            
            offset += size;
            objectCount += objects;
        }
        
        void reset() {
            offset = 16;
            objectCount = 0;
        }
        
        const T& operator[](uint32_t index) const {
            return *(T*)buffer->getData(16 + index * sizeof(T));
        }
        
        T& operator[](uint32_t index) {
            return *(T*)buffer->getData(16 + index * sizeof(T));
        }
        
        void updateObjectCount() {
            buffer->setData(objectCount);
        }
        
        Buffer* getBuffer() { return buffer.get(); }
        const Buffer* getBuffer() const { return buffer.get(); }
        
        uint32_t getObjectCount() const { return objectCount; }
        uint32_t getDataOffset() const { return offset; }
        
    private:
        void resize(uint32_t newSize) {
            size_t oldSize = buffer->getSize();
            void* oldData = buffer->getData();
            
            auto tmp = std::make_unique<Buffer>(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, newSize, VMA_MEMORY_USAGE_CPU_TO_GPU, true);
            tmp->setData(oldData, oldSize);
            
            buffer = std::move(tmp);
            Application::get()->getScene().getActiveShader()->rebindBuffer(buffer.get(), binding);
        }
        
        Renderer* renderer;
        Scene* scene;
        
        std::unique_ptr<Buffer> buffer;
        
        uint32_t binding;
        
        uint32_t offset = 0;
        uint32_t objectCount = 0;
    };
}
