#include <editor/editor_image_preview_window.hpp>
#include <graphics/renderer.hpp>
#include <core/logger.hpp>
#include <core/function.hpp>

namespace vision::editor {
    editor_image_preview_window::editor_image_preview_window() {    
        set_name("Preview##EditorImagePreviewWindow");
    }
    
    void editor_image_preview_window::set_image_data(io::image_info&& desc) {
        m_imageDesc = std::move(desc);
        m_textureHandlesPool.clear();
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
    
    static glm::vec3 convert_hsv_to_rgb(glm::vec3 hsv) {        
        // clamp hsv vector to hsv range
        hsv.r = glm::clamp(hsv.r, 0.0f, 359.0f);
        hsv.g = glm::clamp(hsv.g, 0.0f, 1.0f);
        hsv.b = glm::clamp(hsv.b, 0.0f, 1.0f);

        auto c = hsv.b * hsv.g;
        // unwrap hue
        auto x = c * (1 - glm::abs((hsv.r / 60) - 1));
        auto m = hsv.b - c;

        auto cleanRgb = glm::vec3 { 0 };
        if (hsv.r >= 0 && hsv.r < 60) {
            cleanRgb = glm::vec3 { c, x, 0 };
        } else if (hsv.r >= 60 && hsv.r < 120) {
            cleanRgb = glm::vec3 { x, c, 0 };            
        } else if (hsv.r >= 120 && hsv.r < 180) {
            cleanRgb = glm::vec3 { 0, c, x };                        
        } else if (hsv.r >= 180 && hsv.r < 240) {
            cleanRgb = glm::vec3 { 0, x, c };            
        } else if (hsv.r >= 240 && hsv.r < 300) {
            cleanRgb = glm::vec3 { x, 0, c };            
        } else if (hsv.r >= 300 && hsv.r < 360) {
            cleanRgb = glm::vec3 { c, 0, x };                        
        } else {
            VISION_ASSERT(false, "unknown case {}", hsv.r);
        }
        return { cleanRgb.r + m, cleanRgb.g + m, cleanRgb.b + m};
    }

    static glm::vec3 convert_rgb_to_hsv(glm::vec3 rgb) {
        // clamp rgb vector to rgb range
        rgb = glm::clamp(rgb, glm::vec3 { 0 }, glm::vec3 { 255 });

        // first we are creating a normalized color 
        auto normalizedColor = glm::vec3 {  
            static_cast<float>(rgb.x) / 255.0f, 
            static_cast<float>(rgb.y) / 255.0f, 
            static_cast<float>(rgb.z) / 255.0f, 
        };

        // find maximum and minimum of normalized color
        auto colorMax = std::max({ normalizedColor.r, normalizedColor.g, normalizedColor.b });
        auto colorMin = std::min({ normalizedColor.r, normalizedColor.g, normalizedColor.b });
        auto colorDelta = colorMax - colorMin;            
        auto hsvColor = glm::vec3 { 0 };

        // calculate a hue 
        if (colorDelta == 0) {
            hsvColor.r = 0;
        } else if (colorMax == normalizedColor.r) {
            hsvColor.r = (normalizedColor.g - normalizedColor.b) / colorDelta;
        } else if (colorMax == normalizedColor.g) {
            hsvColor.r = ((normalizedColor.b - normalizedColor.r) / colorDelta) + 2;
        } else if (colorMax == normalizedColor.b) {                
            hsvColor.r = ((normalizedColor.r - normalizedColor.g) / colorDelta) + 4;
        }
        hsvColor.r = 60.0f * hsvColor.r;
        if (hsvColor.r < 0) {
            hsvColor.r += 360.0f;
        }
        if (hsvColor.r >= 360.0f) {
            hsvColor.r = 0.0f;
        }
            
        VISION_ASSERT((hsvColor.r >= 0 && hsvColor.r < 360), "hue out of range ({})", hsvColor.r);
        // now calculate saturation
        if (colorMax == 0) {
            hsvColor.g = 0;
        } else {
            hsvColor.g = (colorDelta / colorMax);
        }
        VISION_ASSERT((hsvColor.g >= 0 && hsvColor.g <= 1), "saturation out of range ({})", hsvColor.g);
        // and last set value
        hsvColor.b = colorMax;
        VISION_ASSERT((hsvColor.b >= 0 && hsvColor.b <= 1), "value out of range ({})", hsvColor.b);
        return hsvColor;
    }

    void editor_image_preview_window::generate_hsv_texture() {
        // we are skipping alpha, because we don't need it because it's exercise restrictions ;d
        static constexpr auto CHANNEL_COUNT = 3;
        const auto size = static_cast<std::size_t>(m_imageDesc.width) * m_imageDesc.height;        
        auto data = std::vector<std::uint8_t>(size * CHANNEL_COUNT);

        for (std::size_t i = 0; i < size; ++i) {
            auto initialRgb = glm::vec3 { 
                m_imageDesc.data[i * CHANNEL_COUNT + 0],
                m_imageDesc.data[i * CHANNEL_COUNT + 1],
                m_imageDesc.data[i * CHANNEL_COUNT + 2] 
            };

            auto hsv = convert_rgb_to_hsv({ initialRgb.r, initialRgb.g, initialRgb.b });
            
            auto convertedRgb = convert_hsv_to_rgb({ hsv.r, hsv.g + 0.5f, hsv.b });            
            data[i * CHANNEL_COUNT + 0] = static_cast<std::uint8_t>(std::round(convertedRgb.r * 255.0f));
            data[i * CHANNEL_COUNT + 1] = static_cast<std::uint8_t>(std::round(convertedRgb.g * 255.0f));
            data[i * CHANNEL_COUNT + 2] = static_cast<std::uint8_t>(std::round(convertedRgb.b * 255.0f));
        }            
        
        auto texture = vision::graphics::texture { };
        texture.create({
            static_cast<std::uint32_t>(m_imageDesc.width),
            static_cast<std::uint32_t>(m_imageDesc.height),
            GL_TEXTURE_2D,
            GL_RGB,
            GL_RGB16,
            GL_UNSIGNED_BYTE,
            reinterpret_cast<void*>(data.data())
        });
            
        m_textureHandlesPool.push_back(std::move(texture));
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
            
            m_textureHandlesPool.push_back(std::move(texture));
        }
    }

    void editor_image_preview_window::draw_images([[maybe_unused]] vision::graphics::gui& gui) {
        if (ImGui::BeginChild("#EditorImagePreviewChild")) {
            for (const auto& handle : m_textureHandlesPool) {
                draw_image(gui, handle.id());
            }
            ImGui::EndChild();
        }
    }

    void editor_image_preview_window::draw_task1_tab_bar([[maybe_unused]] vision::graphics::gui& gui) {
        static auto generate_and_draw = [this]([[maybe_unused]] vision::graphics::gui& gui, core::function<void()> func, bool regenerate) {
            if (regenerate) {
                m_textureHandlesPool.clear();
                func();
            } else {
                if (!m_textureHandlesPool.empty()) {
                    draw_images(gui);
                }
            }
        };

        // TODO: need to find a better way to regenerate 
        static std::int32_t lastTabIndex = -1;
        if (ImGui::BeginTabBar("#EditorPreviewWindowTabBarTask1")) {
            if (ImGui::BeginTabItem("RGB")) {
                generate_and_draw(gui, std::bind(&editor_image_preview_window::generate_rgb_textures, this), lastTabIndex != 0);
                ImGui::EndTabItem();
                lastTabIndex = 0;           
            }
            if (ImGui::BeginTabItem("HSV")) {
                generate_and_draw(gui, std::bind(&editor_image_preview_window::generate_hsv_texture, this), lastTabIndex != 1);                
                ImGui::EndTabItem();
                lastTabIndex = 1;           
            }
            
            if (ImGui::BeginTabItem("Image Resizing")) {
                ImGui::EndTabItem();
                lastTabIndex = 2;           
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
