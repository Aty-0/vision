#pragma once 
#include <editor/editor.hpp>
#include <graphics/texture.hpp>

#include <cstdint>
#include <vector>

namespace vision::editor {
    struct image_preview_desc {
        std::uint8_t* data;
        std::int32_t w;
        std::int32_t h;
    };

    struct editor_image_preview_window : public editor_window {
        editor_image_preview_window();
        virtual void on_render(vision::graphics::gui& gui);

        void set_image_data(image_preview_desc&& desc);
        
        private:
            void draw_task1_tab_bar([[maybe_unused]] vision::graphics::gui& gui);
            void draw_image([[maybe_unused]] vision::graphics::gui& gui, std::int32_t id);
            void generate_rgb_textures();

            image_preview_desc m_imageDesc;
            std::vector<graphics::texture> m_textureHandles;
            std::vector<std::int32_t> m_rgbTextureIds;
    };
}