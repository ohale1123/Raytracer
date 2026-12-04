# A simple ray tracer

## 💡 About

This project is a simple Monte Carlo path tracer implemented in C++ and Vulkan using compute shaders. It gives the user the ability to move around and manipulate a 3D scene. I have implemented the following features:
   * A real-time resizable viewport with a GUI for adjusting a scene.
   * A scene graph system with the ability to save/load from file
   * Support for textures
   * Specular and diffuse reflections
   * Scaling the framebuffer to lower or increase the viewport resolution if needed for performance.
   * Progressive frame accumulation but image is noisy when moving/panning the camera.
   * A from scratch .obj loader

## 👀 Examples

<p align="center">
  <img src="Raytracer/Examples/5.png" width="45%">
  <img src="Raytracer/Examples/4.png" width="45%">
</p>

For more images and scene files: see the examples folder

## 🎮 Controls

| Input | Action |
|--|--|
| WASD | Move horizontally |
| Right-drag | Look |
| Space | Move up
| Shift | Move down

## 📚 Requirements

  * C++ 20
  * Vulkan 1.3 and MoltenVK (Mac) - Rendering
  * GLFW - Inputs and windows
  * STB Image - loading and saving pngs
  * Dear ImGui - User interface

Tested on: macOS

## 🔨 How to run

  * First clone the repo

```console
git clone https://github.com/ohale1123/Raytracer.git
```
  * Install GLFW
  * If not on windows run the following to set the `VULKAN_SDK` environment variable:

```console
source ~/VulkanSDK/<version>/setup-env.sh
```

  * Build using build.cmake or alternately with an IDE of choice:

```console
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

  * To run the final executable:

  ```console
  ./build/Raytracer
  ```

  * If using another build system make sure to set the `PROJECT_DIR` environment variable (for example on Mac):
  
  ```console
  export PROJECT_DIR=/path/to/Raytracer
  ```

## 📑 Planned features

Convolutional neural network to denoise images
