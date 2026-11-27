#include <editor/editor_image_preview_window.hpp>
#include <graphics/renderer.hpp>
#include <core/logger.hpp>

namespace vision::editor {
    editor_image_preview_window::editor_image_preview_window() {    
        set_name("Preview##EditorImagePreviewWindow");
    }
    
    void editor_image_preview_window::set_image_data(io::image_info&& desc) {
        m_imageDesc = std::move(desc);
        m_textureHandles.clear();
        m_rgbTextureIds.clear();
    }

    void editor_image_preview_window::draw_image([[maybe_unused]] vision::graphics::gui& gui, std::int32_t id) {
        ImGui::Image(static_cast<ImTextureID>(id),
        ImVec2 { static_cast<float>(m_imageDesc.width), static_cast<float>(m_imageDesc.height) },
        ImVec2 { 0.0f, 1.0f }, ImVec2 { 1.0f, 0.0f });            
    }

    static constexpr std::uint32_t get_gl_channel(std::uint32_t channel) {
        switch (channel) {
            case 0:
                return GL_RED;
            case 1:
                return GL_GREEN;
            case 2: 
                return GL_BLUE;
            default:
                VISION_ASSERT(false, "unknown format");
                return 0;
        }
    }

    void editor_image_preview_window::generate_hsv_texture() {
        // TODO:
    }

    void editor_image_preview_window::generate_rgb_textures() {
        const auto size = static_cast<std::size_t>(m_imageDesc.width) * m_imageDesc.height;
        
        // we are skipping alpha, because we don't need it because it's exercise restrictions ;d
        static constexpr auto CHANNEL_COUNT = 3;

        for (std::uint32_t channel = 0; channel < CHANNEL_COUNT; ++channel) {
            std::vector<std::uint8_t> channelData(size);
            for (std::size_t i = 0; i < size; ++i) {
                channelData[i] = m_imageDesc.data[i * CHANNEL_COUNT + channel];
            }
            
            auto texture = vision::graphics::texture { };
            texture.create({
                static_cast<std::uint32_t>(m_imageDesc.width),
                static_cast<std::uint32_t>(m_imageDesc.height),
                GL_TEXTURE_2D,
                get_gl_channel(channel),
                GL_RGB16,
                GL_UNSIGNED_BYTE,
                reinterpret_cast<void*>(channelData.data())
            });
            
            m_textureHandles.push_back(std::move(texture));
            m_rgbTextureIds.push_back(texture.id());
        }
    }

    void editor_image_preview_window::draw_task1_tab_bar([[maybe_unused]] vision::graphics::gui& gui) {
        if (ImGui::BeginTabBar("#EditorPreviewWindowTabBarTask1")) {
            if (ImGui::BeginTabItem("RGB")) {
                if (m_rgbTextureIds.empty()) {
                    generate_rgb_textures();
                } else {
                    
                    if (ImGui::BeginChild("#EditorImagePreviewChild")) {
                        for (auto id : m_rgbTextureIds) {
                            draw_image(gui, id);
                        }
                        ImGui::EndChild();
                    }
                }
                ImGui::EndTabItem();           
            }
            if (ImGui::BeginTabItem("HSV")) {
                ImGui::EndTabItem();
            }
    
            if (ImGui::BeginTabItem("Image Resizing")) {
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }

    void editor_image_preview_window::on_render([[maybe_unused]] vision::graphics::gui& gui) {
        if (ImGui::BeginTabBar("Tasks #EditorPreviewWindowTabBarTasks")) {
            if (ImGui::BeginTabItem("Task1")) {
                draw_task1_tab_bar(gui);
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

    }       
} 
