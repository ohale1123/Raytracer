#include "Window.hpp"

#include "RenderContext.hpp"
#include "Renderer.hpp"

#include <GLFW/glfw3.h>

#include <iostream>

#define GET_WINDOW_DATA()  auto windowData = (WindowData*)glfwGetWindowUserPointer(windowHandle); if (!windowData) throw std::runtime_error("Invalid window data");

namespace Raytracer {
    unsigned Window::windowCount = 0;

    Window::Window(const std::string& title, uint32_t width, uint32_t height) : title(title), width(width), height(height) {
        init();
        ++windowCount;
    }

    Window::~Window() {
        glfwDestroyWindow(windowHandle);
        --windowCount;
        
        if (windowCount == 0) {
            glfwTerminate();
        }
    }

    bool Window::shouldClose() const {
        return glfwWindowShouldClose(windowHandle);
    }

    void Window::pollEvents() {
        glfwPollEvents();
        dispatcher.handleInput();
    }

    void Window::init() {
        if (windowCount == 0) {
            if (!glfwInit()) {
                std::cout << "Failed to inialise glwf" << std::endl;
                return;
            }
            
            glfwSetErrorCallback([](int id, const char* message) {
                std::cout << id << " : " << message << std::endl;
            });
            
            glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        }
        
        windowHandle = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
        
        if (!windowHandle) {
            std::cout << "Failed to create the window" << std::endl;
            return;
        }
        
        data.window = this;
        data.dispatcher = &dispatcher;
        
        glfwSetWindowUserPointer(windowHandle, &data);
        
        glfwSetWindowSizeCallback(windowHandle, [](GLFWwindow* windowHandle, int width, int height) {
            GET_WINDOW_DATA();
            auto window = windowData->window;
            
            window->width = width;
            window->height = height;
            
            glfwGetFramebufferSize(windowHandle, (int*)&window->framebufferWidth, (int*)&window->framebufferHeight);
        });
        
        glfwSetKeyCallback(windowHandle, [](GLFWwindow* windowHandle, int key, int scancode, int action, int mods) {
            GET_WINDOW_DATA();
            windowData->dispatcher->handleKeyEvent((uint32_t)key, (uint32_t)action, (uint32_t)mods);
        });
        
        glfwSetCursorPosCallback(windowHandle, [](GLFWwindow* windowHandle, double x, double y) {
            GET_WINDOW_DATA();
            windowData->dispatcher->handleMouseMovedEvent(Vector2{ (float)x, (float)y });
        });
        
        glfwSetMouseButtonCallback(windowHandle, [](GLFWwindow* windowHandle, int button, int action, int mods) {
            GET_WINDOW_DATA();
            windowData->dispatcher->handleMouseButtonEvent((uint32_t)button, (uint32_t)action);
        });
        
        glfwGetFramebufferSize(windowHandle, (int*)&framebufferWidth, (int*)&framebufferHeight);
    }
}
