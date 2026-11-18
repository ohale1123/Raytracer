#pragma once

#include "../UserInterface/Events.hpp"

#include <string>
#include <functional>

class GLFWwindow;

namespace Raytracer {
    class RenderContext;
    class Renderer;

    struct WindowData {
        Window* window;
        EventDispatcher* dispatcher;
    };

    class Window {
    public:
        Window(const std::string& title, uint32_t width, uint32_t height);
        ~Window();
        
        bool shouldClose() const;
        
        void pollEvents();
        
        EventDispatcher& getEventDispatcher() { return dispatcher; }
        const EventDispatcher& getEventDispatcher() const { return dispatcher; }
        
        GLFWwindow* getGLFWWindow() { return windowHandle; }
        const GLFWwindow* getGLFWWindow() const { return windowHandle; }
        
        static inline unsigned getWindowCount() { return windowCount; }
        
        const std::string& getTitle() const { return title; }
        
        uint32_t getWidth() const { return width; }
        uint32_t getHeight() const { return height; }
        
        uint32_t getFramebufferWidth() const { return framebufferWidth; }
        uint32_t getFramebufferHeight() const { return framebufferHeight; }
        
    private:
        void init();
        
        static void errorCallback(int id, const char* message);

        WindowData data;
        EventDispatcher dispatcher;
        
        GLFWwindow* windowHandle;
        std::string title;
        
        uint32_t width;
        uint32_t height;
        
        uint32_t framebufferWidth;
        uint32_t framebufferHeight;
        
        static unsigned windowCount;
    };
}
