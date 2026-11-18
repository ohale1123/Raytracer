#include "UserInterface.hpp"

#include "../Renderer/RenderContext.hpp"
#include "../Renderer/Renderer.hpp"
#include "../Renderer/Window.hpp"

#include "../Renderer/CommandBuffer.hpp"

#include "../Scene/Scene.hpp"
#include "../Scene/Mesh.hpp"
#include "../Scene/GPUData.hpp"

#include "../Application.hpp"

#include "imgui.h"
#include "imgui_internal.h"

#include "imgui_stdlib.h"

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_vulkan.h"

#include <iostream>

namespace Raytracer {
    void SceneHierarchyPanel::render() {
        ImGui::Begin("Scene");
        if (ImGui::CollapsingHeader("Scene graph")) {
            Application::get()->getScene().getRootNode()->accept(this);
        }
        if (ImGui::CollapsingHeader("Raytracing parameters")) {
            ImGui::InputInt("Ray bounces", (int*)&Application::get()->parameters.bounces);
            ImGui::InputInt("Rays per pixel", (int*)&Application::get()->parameters.raysPerPixel);
        }
        if (ImGui::CollapsingHeader("Slightly more advanced parameters")) {
            if (ImGui::InputFloat("Downscaling", &Application::get()->downscaling)) {
                Application::get()->getScene().setCameraMoved();
                Application::get()->downscaling = std::max(0.25f, Application::get()->downscaling);
            }
        }
        
        if (Application::get()->hasRequestedNewScene()) {
            ImGui::OpenPopup("New scene");
        }
        else if (Application::get()->hasRequestedSave()) {
            ImGui::OpenPopup("Save scene");
        }
        else if (Application::get()->hasRequestedLoad()) {
            ImGui::OpenPopup("Load scene");
        }
        else if (Application::get()->hasRequestedScreenshot()) {
            ImGui::OpenPopup("Save sceenshot");
        }
        
        if (ImGui::BeginPopup("New scene")) {
            renderNewScenePanel();
        }
        else if (ImGui::BeginPopup("Save scene")) {
            renderSaveScenePanel();
        }
        else if (ImGui::BeginPopup("Load scene")) {
            renderLoadScenePanel();
        }
        else if (ImGui::BeginPopup("Save sceenshot")) {
            renderScreenshotPanel();
        }
        
        ImGui::GetWindowDrawList();
        ImGui::End();
    }

    void SceneHierarchyPanel::renderScreenshotPanel() {
        ImGui::InputText("Filepath", &screenshotPath);
        
        if (ImGui::Button("Save")) {
            std::ofstream file(screenshotPath);
            if (file.good()) {
                confirmedScreenshot = true;
                ImGui::CloseCurrentPopup();
            }
            else {
                ImGui::OpenPopup("Screenshot error");
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            Application::get()->unrequestScreenshot();
            ImGui::CloseCurrentPopup();
        }
        
        if (ImGui::BeginPopup("Screenshot save error")) {
            ImGui::Text("Failed to save screenshot to file");
            ImGui::EndPopup();
        }
        
        ImGui::EndPopup();
    }

    void SceneHierarchyPanel::renderSaveScenePanel() {
        ImGui::InputText("Filepath", &sceneFilepath);
        if (ImGui::Button("Save")) {
            if (Application::get()->saveScene(sceneFilepath)) {
                Application::get()->unrequestSave();
                ImGui::CloseCurrentPopup();
            }
            else {
                ImGui::OpenPopup("Scene save error");
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            Application::get()->unrequestSave();
            ImGui::CloseCurrentPopup();
        }
        
        if (ImGui::BeginPopup("Scene save error")) {
            ImGui::Text("Failed to save scene to file");
            ImGui::EndPopup();
        }
        
        ImGui::EndPopup();
    }

    void SceneHierarchyPanel::renderLoadScenePanel() {
        ImGui::InputText("Filepath", &sceneFilepath);
        if (ImGui::Button("Load")) {
            try {
                if (Application::get()->loadScene(sceneFilepath)) {
                    Application::get()->unrequestLoad();
                    ImGui::CloseCurrentPopup();
                }
                else {
                    errorMessage = "";
                    ImGui::OpenPopup("Scene load error");
                }
            }
            catch (std::runtime_error error) {
                ImGui::OpenPopup("Scene load error");
                Application::get()->resetScene();
                
                errorMessage = error.what();
                Application::get()->recoverSceneManager();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            Application::get()->unrequestLoad();
            ImGui::CloseCurrentPopup();
        }
        
        if (ImGui::BeginPopup("Scene load error")) {
            if (errorMessage.length() > 0) {
                ImGui::Text("%s", errorMessage.c_str());
            }
            else {
                ImGui::Text("Failed to load scene from file");
            }
            ImGui::EndPopup();
        }
        
        ImGui::EndPopup();
    }

    void SceneHierarchyPanel::renderNewScenePanel() {
        ImGui::InputText("Filepath", &sceneFilepath);
        if (ImGui::Button("Save")) {
            if (Application::get()->saveScene(sceneFilepath)) {
                Application::get()->unrequestNewScene();
                ImGui::CloseCurrentPopup();
                
                Application::get()->resetScene();
            }
            else {
                ImGui::OpenPopup("Scene save error");
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Discard")) {
            Application::get()->unrequestNewScene();
            ImGui::CloseCurrentPopup();
            
            Application::get()->resetScene();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            Application::get()->unrequestNewScene();
            ImGui::CloseCurrentPopup();
        }
        
        if (ImGui::BeginPopup("Scene save error")) {
            ImGui::Text("Failed to save scene to file");
            ImGui::EndPopup();
        }
        
        ImGui::EndPopup();
    }

    void SceneHierarchyPanel::visit(SceneNode* node) {
        if (drawTreeNode(node, "SceneNode")) {
            if (ImGui::InputFloat3("Position", &node->transform.position.x) ||
                ImGui::InputFloat3("Rotation", &node->transform.rotation.x) ||
                ImGui::InputFloat3("Scale", &node->transform.scale.x)) {
                Application::get()->getScene().setUpdated();
            }
            if (ImGui::TreeNode("ChildNodes")) {
                SceneVisitor::visit(node);
                ImGui::TreePop();
            }
            drawNodeButtons(node);
            ImGui::TreePop();
        }
    }

    void SceneHierarchyPanel::visit(Sphere* sphere) {
        if (drawTreeNode(sphere, "Sphere")) {
            if (ImGui::InputFloat3("Position", &sphere->transform.position.x) ||
                ImGui::InputFloat3("Rotation", &sphere->transform.rotation.x) ||
                ImGui::InputFloat3("Scale", &sphere->transform.scale.x) ||
                ImGui::InputFloat("Radius", &sphere->radius)) {
                Application::get()->getScene().setUpdated();
            }
            
            renderMaterialProperties(sphere->material);
            
            if (ImGui::TreeNode("ChildNodes")) {
                SceneVisitor::visit(sphere);
                ImGui::TreePop();
            }
            drawNodeButtons(sphere);
            ImGui::TreePop();
        }
    }

    void SceneHierarchyPanel::visit(Mesh* mesh) {
        if (drawTreeNode(mesh, "Mesh")) {
            if (ImGui::InputFloat3("Position", &mesh->transform.position.x) ||
                ImGui::InputFloat3("Rotation", &mesh->transform.rotation.x) ||
                ImGui::InputFloat3("Scale", &mesh->transform.scale.x)) {
                Application::get()->getScene().setUpdated();
            }
            
            renderMaterialProperties(mesh->material);
            
            if (ImGui::TreeNode("Advanced")) {
                int v = mesh->getBVHDepth();
                if (ImGui::InputInt("BVH depth", &v)) {
                    mesh->setBVHDepth(std::clamp(v, 0, std::min((int)mesh->triangles.size(), 32)));
                    Application::get()->getScene().setUpdated();
                }
                ImGui::TreePop();
            }
            if (ImGui::TreeNode("ChildNodes")) {
                SceneVisitor::visit(mesh);
                ImGui::TreePop();
            }
            drawNodeButtons(mesh);
            ImGui::TreePop();
        }
    }

    bool SceneHierarchyPanel::drawTreeNode(void* ptr, const char* name) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems)
            return false;
        ImGuiID id = window->GetID(ptr);
        return ImGui::TreeNodeBehavior(id, ImGuiTreeNodeFlags_None, name, NULL);
    }

    void SceneHierarchyPanel::renderMaterialProperties(Material& material) {
        if (ImGui::TreeNode("Material")) {
            if (ImGui::ColorEdit3("Colour", &material.colour.x) ||
                ImGui::ColorEdit3("Emissive colour", &material.emissiveColour.x) ||
                ImGui::ColorEdit3("Specular colour", &material.specularColour.x) ||
                ImGui::InputFloat("Luminosity", &material.luminosity) ||
                ImGui::InputFloat("Roughness", &material.roughness) ||
                ImGui::InputFloat("Specular probability", &material.specularProbability)) {
                Application::get()->getScene().setUpdated();
            }
            
            if (ImGui::Button(material.textureIndex > -1 ? "Edit texture" : "Add texture")) {
                ImGui::OpenPopup("Add texture");
            }
            
            if (ImGui::BeginPopup("Add texture")) {
                ImGui::InputText("Filepath", &imageFilepath);
                if (ImGui::Button("Load")) {
                    if (material.loadTexture(imageFilepath)) {
                        Application::get()->getScene().setUpdated();
                        ImGui::CloseCurrentPopup();
                    }
                    else {
                        ImGui::OpenPopup("Image load error");
                    }
                }
                ImGui::SameLine();
                if (material.textureIndex > -1 && ImGui::Button("Remove texture")) {
                    material.textureIndex = -1;
                    Application::get()->getScene().setUpdated();
                    ImGui::CloseCurrentPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) {
                    ImGui::CloseCurrentPopup();
                }
                
                if (ImGui::BeginPopup("Image load error")) {
                    ImGui::Text("Failed to load image from file");
                    ImGui::EndPopup();
                }
                
                ImGui::EndPopup();
            }
            
            ImGui::TreePop();
        }
    }

    void SceneHierarchyPanel::drawNodeButtons(SceneNode* node) {
        if (ImGui::Button("Add node")) {
            ImGui::OpenPopup("Add node");
        }
        
        if (ImGui::Button("Delete node")) {
            if (node->getParentNode()) {
                node->remove();
                node = nullptr;
                
                Application::get()->getScene().setUpdated();
            }
            else {
                ImGui::OpenPopup("Node error");
            }
        }
        
        if (ImGui::BeginPopup("Add node")) {
            if (ImGui::Button("Add scene node")) {
                node->addChildNode(std::make_unique<SceneNode>());
            }
            if (ImGui::Button("Add sphere")) {
                node->addChildNode(std::make_unique<Sphere>());
                Application::get()->getScene().setUpdated();
            }
            if (ImGui::Button("Add mesh")) {
                ImGui::OpenPopup("Add mesh popup");
            }
            drawMeshAddMenu(node);
            ImGui::EndPopup();
        }
        
        if (ImGui::BeginPopup("Node error")) {
            ImGui::Text("Cannot delete the root node");
            ImGui::EndPopup();
        }
    }

    void SceneHierarchyPanel::drawMeshAddMenu(SceneNode* node) {
        if (ImGui::BeginPopup("Add mesh popup")) {
            ImGui::InputText("Mesh file path", &objFilepath);
            if (ImGui::Button("Add mesh")) {
                auto mesh = std::make_unique<Mesh>();
                if (!Mesh::read(mesh.get(), objFilepath)) {
                    ImGui::OpenPopup("Mesh error");
                }
                else {
                    mesh->calculateBVHDepth();
                    node->addChildNode(std::move(mesh));
                    ImGui::CloseCurrentPopup();
                    Application::get()->getScene().setUpdated();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) {
                ImGui::CloseCurrentPopup();
            }
            
            if (ImGui::BeginPopup("Mesh error")) {
                ImGui::Text("Failed to load mesh from file");
                ImGui::EndPopup();
            }
            
            ImGui::EndPopup();
        }
    }

    void MenuBar::render() {
        bool newScene = false;
        bool saveScene = false;
        bool loadScene = false;
        bool saveScreenshot = false;
        
        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("New", "Ctrl+N")) {
                    newScene = true;
                }
                if (ImGui::MenuItem("Save", "Ctrl+S")) {
                    saveScene = true;
                }
                if (ImGui::MenuItem("Open", "Ctrl+O")) {
                    loadScene = true;
                }
                if (ImGui::MenuItem("Screenshot", "Ctrl+1")) {
                    saveScreenshot = true;
                }
                
                ImGui::EndMenu();
            }
            
            ImGui::EndMenuBar();
        }
        
        if (newScene) {
            ImGui::OpenPopup("New Scene");
            newScene = false;
        }
        else if (saveScene) {
            ImGui::OpenPopup("Save scene");
            saveScene = false;
        }
        else if (loadScene) {
            ImGui::OpenPopup("Load scene");
            loadScene = false;
        }
        else if (saveScreenshot) {
            ImGui::OpenPopup("Save screenshot");
            saveScreenshot = false;
        }
        
        if (ImGui::BeginPopup("New Scene")) {
            panel->renderNewScenePanel();
        }
        else if (ImGui::BeginPopup("Save scene")) {
            panel->renderSaveScenePanel();
        }
        else if (ImGui::BeginPopup("Load scene")) {
            panel->renderLoadScenePanel();
        }
        if (ImGui::BeginPopup("Save screenshot")) {
           Application::get()->requestScreenshot();
           panel->renderScreenshotPanel();
       }
    }

    size_t MenuBar::calculateMenuBarSize() {
        auto& style = ImGui::GetStyle();
        return ImGui::GetFontSize() + style.FramePadding.y * 2;
    }
}
