#pragma once

#include "../Maths/Vector.hpp"

#include "../Renderer/Shader.hpp"

#include "imgui_internal.h"

namespace Raytracer {
    class Scene;
    class Renderer;
    class Texture;

    class ShaderLayout;

    class Viewport {
    public:
        Viewport(Texture* texture);
        
        void render();
        
        const iVector2& getSize() const { return imageSize; }
        bool isHovered() const { return hovered; }
        
    private:
        void showImage(const Vector2& uv);
        Vector2 calculateUV();
        
        iVector2 calculateImageSize();
        
        Texture* texture;
        VkDescriptorSet descriptorSet;
        
        bool hovered;

        iVector2 size;
        iVector2 imageSize;
    };
}
