#pragma once

#include "../Maths/Vector.hpp"
#include <unordered_map>

#include <vulkan/vulkan.hpp>

namespace Raytracer {
    class Renderer;
    class Scene;
    class Texture2D;

    struct alignas(16) Material {
        Material(Vector3 colour, Vector3 emissiveColour, float luminosity, float roughness) : colour(colour), emissiveColour(emissiveColour), luminosity(luminosity), roughness(roughness) {}
        
        Material(Vector3 colour, Vector3 emissiveColour, Vector3 specularColour, float luminosity, float roughness, float specularProbability) : colour(colour), emissiveColour(emissiveColour), specularColour(specularColour), luminosity(luminosity), roughness(roughness), specularProbability(specularProbability) {}
        
        Material() = default;
        
        static void clearTextureCache();
        static std::string getFilename(uint32_t textureID);
        
        bool loadTexture(const std::string& filename);
        
        alignas(16) Vector3 colour;
        alignas(16) Vector3 emissiveColour;
        alignas(16) Vector3 specularColour;
        float luminosity = 0.0f;
        float roughness = 0.0f;
        float specularProbability = 0.0f;
        
        int textureIndex = -1;
        
        static uint32_t maxTextureCount;
        
    private:
        std::unique_ptr<Texture2D> getTexture(Renderer* renderer, Scene* scene, const std::string& filename);
        
        static std::vector<std::unique_ptr<Texture2D>> textures;
        static std::unordered_map<std::string, uint32_t> indiciesCache;
        static std::unordered_map<uint32_t, std::string> filenameCache;
    };
}
