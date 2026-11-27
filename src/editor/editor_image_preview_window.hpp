#pragma once 
#include <editor/editor.hpp>
#include <graphics/texture.hpp>

#include <cstdint>
#include <vector>

#include <io/image_loader.hpp>

namespace vision::editor {
    struct editor_image_preview_window : public editor_window {
        editor_image_preview_window();
        virtual void on_render(vision::graphics::gui& gui);

        void set_image_data(io::image_info&& desc);
        
        private:
            void draw_task1_tab_bar([[maybe_unused]] vision::graphics::gui& gui);
            void draw_image([[maybe_unused]] vision::graphics::gui& gui, std::int32_t id);
            void draw_images([[maybe_unused]] vision::graphics::gui& gui);
            void generate_rgb_textures();
            void generate_hsv_texture();
            
            io::image_info m_imageDesc;
            std::vector<graphics::texture> m_textureHandlesPool;
    };
}