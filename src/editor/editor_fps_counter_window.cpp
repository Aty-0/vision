#include <editor/editor_fps_counter_window.hpp>

namespace vision::editor {
    static const auto fpsCounterWindowFlags = ImGuiWindowFlags_::ImGuiWindowFlags_NoBackground 
            | ImGuiWindowFlags_::ImGuiWindowFlags_NoDecoration 
            | ImGuiWindowFlags_::ImGuiWindowFlags_NoDocking 
            | ImGuiWindowFlags_::ImGuiWindowFlags_AlwaysAutoResize 
            | ImGuiWindowFlags_::ImGuiWindowFlags_NoScrollbar 
            | ImGuiWindowFlags_::ImGuiWindowFlags_NoTitleBar 
            | ImGuiWindowFlags_::ImGuiWindowFlags_NoResize 
            | ImGuiWindowFlags_::ImGuiWindowFlags_NoMove 
            | ImGuiWindowFlags_::ImGuiWindowFlags_NoCollapse;

    editor_fps_counter_window::editor_fps_counter_window() {    
        set_name("##EditorFpsCounterWindow");
        set_window_flags(fpsCounterWindowFlags);
    }
    
    void editor_fps_counter_window::on_render([[maybe_unused]] vision::graphics::gui& gui) {
        const auto& io = ImGui::GetIO();
        const auto size = io.DisplaySize;

        ImGui::SetWindowPos({0, size.y - 50.0f});
        ImGui::Text("Fps:%.1f\n", io.Framerate);
    }        
} 
