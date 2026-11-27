#pragma once 
#include <editor/editor.hpp>

namespace vision::editor {
    struct editor_fps_counter_window : public editor_window {
        editor_fps_counter_window();
        virtual void on_render(vision::graphics::gui& gui);       
    };
}