#pragma once

#include "../Maths/Vector.hpp"

#include <GLFW/glfw3.h>

#include <vector>
#include <memory>
#include <unordered_map>

namespace Raytracer {
    class Window;
    class Scene;
    class Camera;

    class Viewport;

    class EventLayer {
    public:
        EventLayer() = default;
        
        virtual bool onKeyEvent(uint32_t key, uint32_t state, uint32_t mods);
        virtual bool onMouseMoved(const Vector2& position);
        virtual bool onMouseButtonEvent(uint32_t button, uint32_t state);
        
        virtual void onInput();
        
    protected:
        std::unordered_map<uint32_t, bool> keys;
        bool mouseMoved = false;
        
        Vector2 mouseLocation;
    };

    class SceneEventLayer : public EventLayer {
    public:
        SceneEventLayer(Window& window, Viewport* viewport);
        
        virtual void onInput() override;
        
    private:
        Vector2 getMousePos();
        
        Camera& camera;
        Viewport* viewport;
        
        Window& window;
    };

    class UserInterfaceEventLayer : public EventLayer {
    public:
        UserInterfaceEventLayer(Viewport* viewport) : viewport(viewport) {}
        
        virtual bool onKeyEvent(uint32_t key, uint32_t state, uint32_t scancode) override;
        virtual bool onMouseMoved(const Vector2& position) override;
        virtual bool onMouseButtonEvent(uint32_t button, uint32_t state) override;
        
    private:
        bool checkKeybind(uint32_t key, uint32_t mods);
        
        Viewport* viewport;
    };


    class EventDispatcher {
    public:
        EventDispatcher() = default;
        
        void handleKeyEvent(uint32_t key, uint32_t state, uint32_t mods);
        void handleMouseButtonEvent(uint32_t button, uint32_t state);
        void handleMouseMovedEvent(const Vector2& position);
        
        void handleInput();
        
        void addLayer(std::unique_ptr<EventLayer> layer) { layers.push_back(std::move(layer)); }
        
    private:
        std::vector<std::unique_ptr<EventLayer>> layers;
    };
}
