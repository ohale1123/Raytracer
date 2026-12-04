cmake_minimum_required(VERSION 3.21)
project(Raytracer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS Raytracer/*.cpp)

set(IMGUI_DIR Raytracer/External/imgui)
set(STB_IMAGE Raytracer/External/stb)

set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
)

add_executable(Raytracer ${SOURCES} ${IMGUI_SOURCES})

target_include_directories(Raytracer PRIVATE
    Raytracer/src
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    Raytracer/External/stb
)

target_link_libraries(Raytracer PRIVATE Vulkan::Vulkan glfw)

# Bake the project folder into the program, so nobody has to set PROJECT_DIR
target_compile_definitions(Raytracer PRIVATE
    PROJECT_DIR_DEFAULT="${CMAKE_CURRENT_SOURCE_DIR}/Raytracer")
