#include <editor/editor_image_preview_window.hpp>
#include <graphics/renderer.hpp>
#include <core/logger.hpp>

namespace vision::editor {
    editor_image_preview_window::editor_image_preview_window() {    
        set_name("Preview##EditorImagePreviewWindow");
    }
    
    void editor_image_preview_window::set_image_data(image_preview_desc&& desc) {
        m_imageDesc = std::move(desc);
        m_textureHandles.clear();
        m_rgbTextureIds.clear();
    }

    void editor_image_preview_window::draw_image([[maybe_unused]] vision::graphics::gui& gui, std::int32_t id) {
        ImGui::Image(static_cast<ImTextureID>(id),
        ImVec2 { static_cast<float>(m_imageDesc.w), static_cast<float>(m_imageDesc.h) },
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
    void editor_image_preview_window::generate_rgb_textures() {
        const auto size = static_cast<std::size_t>(m_imageDesc.w) * m_imageDesc.h;
        
        for (std::uint32_t channel = 0; channel < 3; ++channel) {
            std::vector<std::uint8_t> channelData(size);
            for (std::size_t i = 0; i < size; ++i) {
                channelData[i] = m_imageDesc.data[i * 3 + channel];
            }
            
            auto texture = vision::graphics::texture { };
            texture.create({
                static_cast<std::uint32_t>(m_imageDesc.w),
                static_cast<std::uint32_t>(m_imageDesc.h),
                GL_TEXTURE_2D,
                get_gl_channel(channel),
                GL_RGB16,
                GL_UNSIGNED_BYTE,
                false,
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
