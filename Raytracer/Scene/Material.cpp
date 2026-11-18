#include "Material.hpp"

#include "../Application.hpp"

#include "GPUData.hpp"

#include "../Renderer/Texture.hpp"

#include "stb_image.h"
#include "stb_image_write.h"

namespace Raytracer {
    uint32_t Material::maxTextureCount;

    std::vector<std::unique_ptr<Texture2D>> Material::textures;
    std::unordered_map<std::string, uint32_t> Material::indiciesCache;
    std::unordered_map<uint32_t, std::string> Material::filenameCache;

    void Material::clearTextureCache() {
        textures.clear(); //Deletes textures
    }

    std::string Material::getFilename(uint32_t textureID) {
        if (filenameCache.find(textureID) == filenameCache.end()) {
            return "";
        }
        
        return filenameCache.at(textureID);
    }

    bool Material::loadTexture(const std::string& filename) {
        auto scene = &Application::get()->getScene();
        auto renderer = &Application::get()->getRenderer();
        
        if (textures.size() > maxTextureCount) {
            return false;
        }
        
        if (indiciesCache.find(filename) == indiciesCache.end()) {
            auto texture = getTexture(renderer, scene, filename);
            if (!texture) {
                return false;
            }
            
            textureIndex = (uint32_t)scene->getGPUData()->getTextures().size();
            
            indiciesCache.insert(std::make_pair(filename, textureIndex));
            filenameCache.insert(std::make_pair(textureIndex, filename));
            
            //GPU data shouldn't own all the textures
            scene->getGPUData()->getTextures().push_back(texture.get());
            textures.push_back(std::move(texture));
        }
        
        textureIndex = indiciesCache.at(filename);
        return true;
    }

    std::unique_ptr<Texture2D> Material::getTexture(Renderer* renderer, Scene* scene, const std::string& filename) {
        int width, height, channels;
        
        stbi_uc* imageData = stbi_load(filename.c_str(), &width, &height, &channels, 4);
        if (!imageData) return nullptr;
        
        Buffer stagingBuffer(VK_BUFFER_USAGE_TRANSFER_SRC_BIT, width * height * 4);
        
        auto image = std::make_unique<Texture2D>(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, width, height, 4);
        image->transitionLayout(VK_IMAGE_LAYOUT_GENERAL, VK_ACCESS_NONE, VK_ACCESS_SHADER_READ_BIT);
        
        stagingBuffer.setData(imageData, image->getSize());
        image->copy(&stagingBuffer, iVector2{ width, height });
        
        stbi_image_free(imageData);
        
        return image;
    }
}
