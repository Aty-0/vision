#include <editor/editor_menu_bar.hpp>
#include <editor/editor.hpp>
#include <editor/editor_fps_counter_window.hpp>
#include <core/logger.hpp>
#include <core/window.hpp>

namespace vision::editor {
    void editor_menu_bar::render(vision::graphics::gui& gui) {
        static bool showImGuiDemoWindow = false;

        if (showImGuiDemoWindow) {
            ImGui::ShowDemoWindow(&showImGuiDemoWindow);
        }

        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Load (.bmp)")) {

                }

                ImGui::Separator();
                if (ImGui::MenuItem("Save Log file")) {
                    vision::core::log.save("vision.log");
                }

                if (ImGui::MenuItem("Clear logger buffer")) {
                    vision::core::log.clear();
                }
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("View")) {
    
                if (ImGui::MenuItem("ImGui Demo Window")) {
                    showImGuiDemoWindow = !showImGuiDemoWindow;
                }

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("Other")) {
                static auto& window = core::window::instance();
                const auto vsync = window.vsync();

                if (ImGui::MenuItem(vsync ? "Disable Vsync" : "Enable Vsync")) {                    
                    window.set_vsync(!vsync);    
                }

                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }
        
// TODO: Restore or remove
/*
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_MenuBarBg));
        if (ImGui::BeginChild("##Toolbar", ImVec2(0, ImGui::GetFrameHeight()), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
            ImGui::Dummy({ 5.0f, 0.0f });
            ImGui::SameLine();
            editor.renderMenuBarButtons(gui);
        }
        ImGui::EndChild();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetStyle().ItemSpacing.y);
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
*/
    }
}