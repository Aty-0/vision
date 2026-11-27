#pragma once
#include <imgui.h>
#include <core/singleton.hpp>

namespace vision::graphics {
    class gui : public core::singleton<gui> {
        public:
            gui() = default;
            ~gui() = default;

            void init();
            void destroy();
            void begin_dockspace_window();
            void dockspace();
            void end_dockspace_window();
            void begin();
            void end();  

    };
}