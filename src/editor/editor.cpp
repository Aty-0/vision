#include <editor/editor.hpp>
#include <editor/editor_fps_counter_window.hpp>
#include <editor/editor_image_preview_window.hpp>

namespace vision::editor {
    editor::editor() : m_windows({ 
        std::make_shared<editor_fps_counter_window>(), 
        std::make_shared<editor_image_preview_window>() 
    }) {

    }

    editor::~editor() {
        m_windows.clear();
    }
                    
    void editor::render(vision::graphics::gui& gui) {
        for (const auto& window : m_windows) {
            window->render(gui);
        }
    }
}