#include <editor/editor_menu_bar.hpp>
#include <editor/editor.hpp>
#include <editor/editor_fps_counter_window.hpp>
#include <editor/editor_image_preview_window.hpp>

#include <core/logger.hpp>
#include <core/window.hpp>

#include <io/image_loader.hpp>
#include <other/image_dialog.hpp>

namespace vision::editor {
    void editor_menu_bar::render(vision::graphics::gui& gui) {
        static bool showImGuiDemoWindow = false;

        if (showImGuiDemoWindow) {
            ImGui::ShowDemoWindow(&showImGuiDemoWindow);
        }

        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Load picture")) {
                    if (auto path = other::open_image_dialog(); path.has_value()) {
                        auto image = io::image_loader::load(path.value().string());
                        if (!image.has_value()) {
                            VISION_ERROR("Can't set new image path:({})", path.value().string());
                            return;
                        }
                        auto& editor = editor::instance();
                        editor.get<editor_image_preview_window>()->set_image_data(std::move(image.value()));
                    }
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
    }
}