# 💡 About

This project is a simple Monte Carlo ray tracer implemented in C++ and Vulkan. It gives the user the ability to move around and manipulate a 3D scene. Its comes with the following:
   * A real-time resizable viewport with a GUI for adjusting a scene.
   * A scene graph system with the ability to save/load from file
   * Support for textures
   * Specular and diffuse reflections
   * Scaling the framebuffer to lower or increase the viewport resolution if needed for performance.
   * Denoising using progressive frame accumulation but image is noisy when moving/panning the camera.
   * A from scratch .obj loader

# 👀 Examples

<p align="left">
  <img src="Raytracer/Examples/5.png" width="45%">
</p>

<p align="left">
  <img src="Raytracer/Examples/4.png" width="45%">
</p>

For more images and scene files: see the examples folder

# 📚 Libraries and dependancies

 * Vulkan and MoltenVk - Rendering
 * STB Image - loading and saving pngs
 * Dear ImGui - User interface
