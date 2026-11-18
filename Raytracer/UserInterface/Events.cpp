#include "Events.hpp"

#include "../Scene/Scene.hpp"
#include "../Scene/Camera.hpp"

#include "../Application.hpp"
#include "Viewport.hpp"

#include "../Renderer/Window.hpp"

#include "imgui.h"

namespace Raytracer {
    bool EventLayer::onKeyEvent(uint32_t key, uint32_t state, uint32_t mods) {
        keys[key] = state;
        return false;
    }

    bool EventLayer::onMouseMoved(const Vector2& position) {
        mouseMoved = true;
        mouseLocation = position;
        
        return false;
    }

    bool EventLayer::onMouseButtonEvent(uint32_t button, uint32_t state) {
        keys[button] = state;
        return false;
    }

    void EventLayer::onInput() {
        mouseMoved = false;
    }

    bool UserInterfaceEventLayer::onKeyEvent(uint32_t key, uint32_t state, uint32_t mods) {
        if (checkKeybind(key, mods) && ImGui::GetIO().WantCaptureKeyboard) {
            return EventLayer::onKeyEvent(key, state, mods);
        }
        
        return false;
    }

    bool UserInterfaceEventLayer::onMouseMoved(const Vector2& position) {
        if (ImGui::GetIO().WantCaptureMouse) {
            return EventLayer::onMouseMoved(position);
        }
        
        return false;
    }

    bool UserInterfaceEventLayer::onMouseButtonEvent(uint32_t button, uint32_t state) {
        if (ImGui::GetIO().WantCaptureMouse) {
            return EventLayer::onMouseButtonEvent(button, state);
        }
        
        return false;
    }

    bool UserInterfaceEventLayer::checkKeybind(uint32_t key, uint32_t mods) {
        if ((mods & GLFW_MOD_CONTROL) == GLFW_MOD_CONTROL) {
            switch (key) {
                case GLFW_KEY_1:
                    Application::get()->requestScreenshot();
                    return false;
                case GLFW_KEY_S:
                    Application::get()->requestSave();
                    return false;
                case GLFW_KEY_O:
                    Application::get()->requestLoad();
                    return false;
                case GLFW_KEY_N:
                    Application::get()->requestNewScene();
                    return false;
                default:
                    return true;
            }
        }
        
        return true;
    }

    SceneEventLayer::SceneEventLayer(Window& window, Viewport* viewport) : window(window), camera(Application::get()->getScene().camera), viewport(viewport) {}

    void SceneEventLayer::onInput() {
        if (viewport->isHovered() || camera.enabledRotation()) {
            if (keys[GLFW_KEY_W] == GLFW_PRESS) {
                camera.moveInZ(0.01f);
                Application::get()->getScene().setCameraMoved();
            }
            else if (keys[GLFW_KEY_S] == GLFW_PRESS) {
                camera.moveInZ(-0.01f);
                Application::get()->getScene().setCameraMoved();
            }
            
            if (keys[GLFW_KEY_A] == GLFW_PRESS) {
                camera.moveInX(-0.01f);
                Application::get()->getScene().setCameraMoved();
            }
            else if (keys[GLFW_KEY_D] == GLFW_PRESS) {
                camera.moveInX(0.01f);
                Application::get()->getScene().setCameraMoved();
            }
            
            if (keys[GLFW_KEY_SPACE] == GLFW_PRESS) {
                camera.moveInY(0.01f);
                Application::get()->getScene().setCameraMoved();
            }
            else if (keys[GLFW_KEY_LEFT_SHIFT] == GLFW_PRESS) {
                camera.moveInY(-0.01f);
                Application::get()->getScene().setCameraMoved();
            }
        }
        
        if (keys[GLFW_MOUSE_BUTTON_LEFT] == GLFW_PRESS) {
            if (viewport->isHovered() && !camera.enabledRotation()) {
                glfwSetInputMode(window.getGLFWWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                
                camera.setMousePosition(getMousePos());
                camera.shouldRotate = true;
                
                return;
            }
        }
        else {
            glfwSetInputMode(window.getGLFWWindow(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            camera.shouldRotate = false;
        }
        
        if (mouseMoved && camera.enabledRotation()) {
            camera.rotate(getMousePos());
            Application::get()->getScene().setCameraMoved();
        }
    }

    Vector2 SceneEventLayer::getMousePos() {
        Vector2 location = mouseLocation;
        
        location.x /= (double)window.getFramebufferWidth();
        location.y /= (double)window.getFramebufferHeight();
        
        return location;
    }

    void EventDispatcher::handleKeyEvent(uint32_t key, uint32_t state, uint32_t mods) {
        for (auto iter = layers.rbegin(); iter != layers.rend(); ++iter) {
            auto& layer = *iter;
            if (layer->onKeyEvent(key, state, mods)) break;
        }
    }

    void EventDispatcher::handleMouseMovedEvent(const Vector2& position) {
        for (auto iter = layers.rbegin(); iter != layers.rend(); ++iter) {
            auto& layer = *iter;
            if (layer->onMouseMoved(position)) break;
        }
    }

    void EventDispatcher::handleMouseButtonEvent(uint32_t button, uint32_t state) {
        for (auto iter = layers.rbegin(); iter != layers.rend(); ++iter) {
            auto& layer = *iter;
            if (layer->onMouseButtonEvent(button, state)) break;
        }
    }

    void EventDispatcher::handleInput() {
        for (auto iter = layers.rbegin(); iter != layers.rend(); ++iter) {
            auto& layer = *iter;
            layer->onInput();
        }
    }
}
