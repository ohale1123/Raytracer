#include "Viewport.hpp"

#include "../Renderer/RenderContext.hpp"
#include "../Renderer/Renderer.hpp"
#include "../Renderer/Window.hpp"
#include "../Renderer/Texture.hpp"
#include "../Scene/Scene.hpp"

#include "../Application.hpp"

#include "backends/imgui_impl_vulkan.h"

#include <GLFW/glfw3.h>

namespace Raytracer {
    Viewport::Viewport(Texture* texture) : texture(texture), imageSize(Application::get()->downscaling, Application::get()->downscaling) {
        descriptorSet = ImGui_ImplVulkan_AddTexture(Application::get()->getScene().getCurrentFrame()->getImageSampler(), Application::get()->getScene().getCurrentFrame()->getImageView(), Application::get()->getScene().getCurrentFrame()->getImageLayout());
    }

    void Viewport::render() {
        bool open;
        ImGui::Begin("Viewport", &open, ImGuiWindowFlags_NoScrollbar);
        
        hovered = ImGui::IsWindowHovered();
        
        uint32_t width = ImGui::GetWindowWidth();
        uint32_t height = ImGui::GetWindowHeight();
        
        if (size.x != width || size.y != height) {
            if (Application::get()->getScene().resizeFrame(width, height)) {
                ImGui_ImplVulkan_RemoveTexture(descriptorSet);
                descriptorSet = ImGui_ImplVulkan_AddTexture(Application::get()->getScene().getCurrentFrame()->getImageSampler(), Application::get()->getScene().getCurrentFrame()->getImageView(), Application::get()->getScene().getCurrentFrame()->getImageLayout());
            }
            
            size.x = width;
            size.y = height;
            
            imageSize = calculateImageSize();
        }
        
        //If downscaling changes
        Application::get()->parameters.viewportSize = Application::get()->getRenderer().getFramebufferSize(imageSize);
        
        Application::get()->parameters.viewportSize.x = (float)Application::get()->parameters.viewportSize.x / Application::get()->downscaling;
        Application::get()->parameters.viewportSize.y = (float)Application::get()->parameters.viewportSize.y / Application::get()->downscaling;
        
        auto uv = Vector2::min(calculateUV(), Vector2(1.0f, 1.0f));
        
        showImage(uv);
        ImGui::End();
    }

    void Viewport::showImage(const Vector2& uv) {
        ImGuiID id = ImGui::GetCurrentContext()->CurrentWindow->GetID("RenderedImage");
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
        ImGui::ImageButtonEx(id, descriptorSet, ImVec2(imageSize.x, imageSize.y), ImVec2(0, 0), ImVec2(uv.u, uv.v), ImVec4(0, 0, 0, 0), ImVec4(1, 1, 1, 1));
        ImGui::PopStyleVar();
    }

    Vector2 Viewport::calculateUV() {
        return Vector2 {
            ((float)Application::get()->parameters.viewportSize.x) / Application::get()->getScene().getCurrentFrame()->getWidth(),
            ((float)Application::get()->parameters.viewportSize.y) / Application::get()->getScene().getCurrentFrame()->getHeight()
        };
    }

    iVector2 Viewport::calculateImageSize() {
        iVector2 imageSize(size.x, size.y);
        
        imageSize.x -= ImGui::GetCurrentContext()->Style.WindowPadding.x * 2;
        imageSize.y -= ImGui::GetCurrentContext()->Style.WindowPadding.y * 2;
        
        return iVector2::max(imageSize, iVector2(1, 1));
    }
}
