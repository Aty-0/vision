#include <editor/editor_image_preview_window.hpp>
#include <graphics/renderer.hpp>
#include <core/logger.hpp>
#include <core/function.hpp>

namespace vision::editor {
    editor_image_preview_window::editor_image_preview_window() :
        m_currentTab { tab_type::RGB },
        m_imageDesc { },
        m_textureQueue { },
        m_tabTexturesPool { },
        m_isGenerating { },
        m_generation { 0 },
        m_taskMutex { },
        m_taskCV { },
        m_tasks { },
        m_taskThread { [this](std::stop_token stopToken) { wait_for_tasks(stopToken); } } {
        set_name("Preview##EditorImagePreviewWindow");
    }
    
    void editor_image_preview_window::clear() {
        std::lock_guard lock { m_taskMutex };
        ++m_generation;

        for (auto& pool : m_tabTexturesPool) {
            pool.clear();
        }
        m_isGenerating.fill(false);

        while (!m_textureQueue.empty()) {
            m_textureQueue.pop();
        }
        while (!m_tasks.empty()) {
            m_tasks.pop();
        }
    }

    void editor_image_preview_window::wait_for_tasks(std::stop_token stopToken) {
        while (!stopToken.stop_requested()) {
            std::function<void()> current;
            {
                std::unique_lock lock { m_taskMutex };
                m_taskCV.wait(lock, stopToken, [this]() { return !m_tasks.empty(); });

                if (stopToken.stop_requested() && m_tasks.empty()) {
                    return;
                }

                if (!m_tasks.empty()) {
                    current = std::move(m_tasks.front());
                    m_tasks.pop();
                }
            }

            if (current) {
                current();
            }

        }        
    }

    void editor_image_preview_window::set_image_data(io::image_info&& desc) {
        ++m_generation;
        m_imageDesc = std::move(desc);
        for (auto& pool : m_tabTexturesPool) {
            pool.clear();
        }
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
        auto x = c * (1.0f - glm::abs(glm::mod(hsv.r / 60.0f, 2.0f) - 1.0f));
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

        hsvColor.r = glm::mod(hsvColor.r, 360.0f);
        if (hsvColor.r < 0.0f) {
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

    void editor_image_preview_window::generate_hsv_texture(tab_type tab, glm::vec3 addHsv) {
        const auto gen = m_generation.load();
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
            auto convertedRgb = glm::clamp(convert_hsv_to_rgb({ hsv.r + addHsv.r, hsv.g + addHsv.g, hsv.b + addHsv.b }), 0.0f, 1.0f);            
            data[i * CHANNEL_COUNT + 0] = static_cast<std::uint8_t>(glm::round(convertedRgb.r * 255.0f));
            data[i * CHANNEL_COUNT + 1] = static_cast<std::uint8_t>(glm::round(convertedRgb.g * 255.0f));
            data[i * CHANNEL_COUNT + 2] = static_cast<std::uint8_t>(glm::round(convertedRgb.b * 255.0f));
        }            
        
        std::lock_guard lock { m_taskMutex };
        m_textureQueue.push({{
            static_cast<std::uint32_t>(m_imageDesc.width),
            static_cast<std::uint32_t>(m_imageDesc.height),
            GL_TEXTURE_2D,
            GL_RGB,
            GL_RGB16,
            GL_UNSIGNED_BYTE,
            nullptr
        }, std::move(data), tab, gen});            
    }

    void editor_image_preview_window::generate_rgb_textures(tab_type tab) {
        const auto gen = m_generation.load();
        const auto size = static_cast<std::size_t>(m_imageDesc.width) * m_imageDesc.height;        
        // we are skipping alpha, because we don't need it because it's exercise restrictions ;d
        static constexpr auto CHANNEL_COUNT = 3;

        for (std::uint32_t channel = 0; channel < CHANNEL_COUNT; ++channel) {
            std::vector<std::uint8_t> channelData(size);
            for (std::size_t i = 0; i < size; ++i) {
                channelData[i] = m_imageDesc.data[i * CHANNEL_COUNT + channel];
            }

            std::lock_guard lock { m_taskMutex };
            m_textureQueue.push({{
                static_cast<std::uint32_t>(m_imageDesc.width),
                static_cast<std::uint32_t>(m_imageDesc.height),
                GL_TEXTURE_2D,
                get_gl_channel(channel),
                GL_RGB16,
                GL_UNSIGNED_BYTE,
                nullptr
            }, std::move(channelData), tab, gen});
        }
    }

    void editor_image_preview_window::update_texture_queue() {
        auto finalQueue = std::queue<pending_texture_desc>{ };
        {
            std::lock_guard lock { m_taskMutex };
            std::swap(finalQueue, m_textureQueue);
        }
        

        while (!finalQueue.empty()) {
            auto pending = std::move(finalQueue.front());
            finalQueue.pop();
            if (pending.gen != m_generation.load()) {
                continue;
            }

            auto texture = vision::graphics::texture { };
            pending.desc.data = reinterpret_cast<std::uint8_t*>(pending.data.data());            
            texture.create(pending.desc);

            const auto index = static_cast<std::size_t>(pending.tab);
            m_tabTexturesPool[index].push_back(std::move(texture));
            m_isGenerating[index] = false;
        }
    }

    void editor_image_preview_window::draw_images([[maybe_unused]] vision::graphics::gui& gui, std::span<vision::graphics::texture> pool) {
        if (ImGui::BeginChild("#EditorImagePreviewChild")) {
            if (pool.empty()) {
                ImGui::Text("Generating...");
            } else {
                for (const auto& handle : pool) {
                    const auto windowSize = ImGui::GetWindowSize();
                    const auto ratio = windowSize.x / windowSize.y;

                    ImGui::Image(static_cast<ImTextureID>(handle.id()),
                        ImVec2 { static_cast<float>(m_imageDesc.width / ratio), static_cast<float>(m_imageDesc.height / ratio) },
                        ImVec2 { 0.0f, 1.0f }, ImVec2 { 1.0f, 0.0f });  
                }
            }

            ImGui::EndChild();
        }
    }

    void editor_image_preview_window::draw_task1_tab_bar([[maybe_unused]] vision::graphics::gui& gui) {
        if (ImGui::BeginTabBar("#EditorPreviewWindowTabBarTask1")) {
            if (ImGui::BeginTabItem("RGB")) {
                draw_tab_content(gui, tab_type::RGB, &editor_image_preview_window::generate_rgb_textures);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("HSV")) {
                static auto hsv = glm::vec3 { 0.0f, 0.0f, 0.0f };
                bool changed = ImGui::SliderFloat("Hue", &hsv.r, 0.0f, 359.0f);
                changed |= ImGui::SliderFloat("Saturation", &hsv.g, 0.0f, 1.0f);
                changed |= ImGui::SliderFloat("Value", &hsv.b, 0.0f, 1.0f);
                
                if (changed) {
                    clear();
                } else {
                    draw_tab_content(gui, tab_type::HSV, &editor_image_preview_window::generate_hsv_texture, hsv);
                }
    
                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Image Resizing")) {
                ImGui::EndTabItem();          
            }
            ImGui::EndTabBar();
        }
    }

    void editor_image_preview_window::on_render([[maybe_unused]] vision::graphics::gui& gui) {        
        if (ImGui::Button("Clear")) {
            clear();
        }
        if (ImGui::BeginTabBar("Tasks #EditorPreviewWindowTabBarTasks")) {
            if (ImGui::BeginTabItem("Task1")) {
                draw_task1_tab_bar(gui);
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        // waiting for new texture 
        update_texture_queue();
    }       
} 
