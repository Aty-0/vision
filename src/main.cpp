#include <iostream>
#include <core/logger.hpp>
#include <io/bmp.hpp>
#include <graphics/renderer.hpp>
#include <core/window.hpp>

#include <graphics/gui.hpp>
#include <editor/editor.hpp>
#include <editor/editor_menu_bar.hpp>
#include <editor/editor_image_preview_window.hpp>

#include <io/image_loader.hpp>

inline constexpr std::string_view get_load_status_str(vision::io::bmp::load_status status) {
    switch (status) {
        case vision::io::bmp::load_status::bad_header: return "bad_header";
        case vision::io::bmp::load_status::bad_dip_header: return "bad_dip_header";
        case vision::io::bmp::load_status::bad_pixel_data: return "bad_pixel_data";
        case vision::io::bmp::load_status::failed_to_load_file: return "failed_to_load_file";
        case vision::io::bmp::load_status::ok: return "ok";
        default: return "unk";
    }
}

static constexpr std::string_view DEFAULT_APP_NAME = "vision";

static void add_image_to_preview_window(vision::editor::editor& editor) {
    //auto image = vision::io::bmp { };
    //auto status = image.load("1.bmp");
    //auto& imageDipHeader = image.get_dip_header();
    //VISION_ASSERT(status == vision::io::bmp::load_status::ok, "Can't load image {}", get_load_status_str(status));

    auto image = vision::io::image_loader::load("1.png");
    if (image.has_value()) {
        auto previewWindow = editor.get<vision::editor::editor_image_preview_window>();
        previewWindow->set_image_data(std::move(image.value()));
    } else {
        VISION_ASSERT(false, "failed to load default image");
    }
}

int main(int, char**) {    
    auto& window = vision::core::window::instance();
    window.create(DEFAULT_APP_NAME);
        
    auto& renderer = vision::graphics::renderer::instance();
    renderer.init();

    auto& gui = vision::graphics::gui::instance();
    gui.init();
    
    auto& editor = vision::editor::editor::instance();
    add_image_to_preview_window(editor);

    auto menuBar = vision::editor::editor_menu_bar { };

    auto on_destroy = [&]() {
        gui.destroy();
        window.destroy();
        vision::core::log.save("cat.log");
    };

    auto on_loop = [&]() {
        renderer.clear();
        gui.begin();
        gui.begin_dockspace_window();
        {
            menuBar.render(gui);
            gui.dockspace(); 
            {
                editor.render(gui);
            }
        }
        
        gui.end_dockspace_window();
        gui.end();
        window.swap_and_pool();
    };

    while (!window.should_close()) {
        on_loop();
    }
    
    on_destroy();

    return 1;
}
