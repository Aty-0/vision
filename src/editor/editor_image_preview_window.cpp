#include <editor/editor_image_preview_window.hpp>
#include <graphics/renderer.hpp>
#include <core/logger.hpp>
#include <core/function.hpp>
#include <algorithms/convert_hsv.hpp>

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
        m_taskThread { [this](std::stop_token stopToken) { wait_for_tasks(stopToken); } },
        m_refreshImage { false },
        m_imageScale { 1.0f },
        m_additionalHSV { 0 },
        m_dstResolution { 128 } {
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

        m_refreshImage = false;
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

            auto hsv = algorithms::convert_rgb_to_hsv({ initialRgb.r, initialRgb.g, initialRgb.b });            
            auto convertedRgb = glm::clamp(algorithms::convert_hsv_to_rgb({ hsv.r + addHsv.r, hsv.g + addHsv.g, hsv.b + addHsv.b }), 0.0f, 1.0f);            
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

    struct biliniar_interpolation_result {
        glm::uvec4 indeces;
        glm::vec4 areaBounds;
    };

    void editor_image_preview_window::generate_resized_texture(tab_type tab, glm::uvec2 dstResolution) {
        auto biliniar_interpolation = [](glm::uvec2 srcRes, 
            glm::uvec2 dstRes, glm::uvec2 dstCoords, std::uint32_t totalChannelsCount) -> biliniar_interpolation_result {
                // build a sample coords
                auto sampleCoords = glm::vec2 {
                    (static_cast<float>(dstCoords.x) + 0.5f) * static_cast<float>(srcRes.x) / static_cast<float>(dstRes.x) - 0.5f,
                    (static_cast<float>(dstCoords.y) + 0.5f) * static_cast<float>(srcRes.y) / static_cast<float>(dstRes.y) - 0.5f
                };
                sampleCoords = glm::clamp(sampleCoords, glm::vec2 { 0.0f }, glm::vec2 { srcRes.x - 1, srcRes.y - 1 });

                const auto x1 = static_cast<std::size_t>(sampleCoords.x);
                const auto y1 = static_cast<std::size_t>(sampleCoords.y);
                const auto x2 = std::min(x1 + 1, static_cast<std::size_t>(srcRes.x - 1));
                const auto y2 = std::min(y1 + 1, static_cast<std::size_t>(srcRes.y - 1));
                

                const auto fracOffset = glm::vec2 {
                    sampleCoords.x - x1, // a
                    sampleCoords.y - y1 // b
                };
                
                const auto areaWeight = glm::vec4 {
                    (1 - fracOffset.x) * (1 - fracOffset.y), // 1.1
                    fracOffset.x * (1 - fracOffset.y), // 2.1
                    (1 - fracOffset.x) * fracOffset.y, // 1.2
                    fracOffset.x * fracOffset.y, // 2.2
                };

                const auto indeces = glm::uvec4 { 
                    (y1 * srcRes.x + x1) * totalChannelsCount,
                    (y1 * srcRes.x + x2) * totalChannelsCount,
                    (y2 * srcRes.x + x1) * totalChannelsCount,
                    (y2 * srcRes.x + x2) * totalChannelsCount,
                };

                return biliniar_interpolation_result {
                    indeces,
                    areaWeight
                };
        };

        const auto gen = m_generation.load();

        static constexpr auto CHANNEL_COUNT = 3;
 
        const auto srcRes = glm::uvec2 { m_imageDesc.width, m_imageDesc.height };
        const auto dstSize = static_cast<std::size_t>(dstResolution.x) * dstResolution.y;
        auto dstData = std::vector<std::uint8_t>(dstSize * CHANNEL_COUNT);
        for (std::size_t i = 0; i < dstSize; ++i) {
            auto dstCoords = glm::uvec2 {
                i % dstResolution.x,
                static_cast<std::uint32_t>(i / dstResolution.x)
            };

            auto result = biliniar_interpolation(srcRes, dstResolution, dstCoords, CHANNEL_COUNT);

            for (std::int32_t channel = 0; channel < CHANNEL_COUNT; ++channel) {
                dstData[i * CHANNEL_COUNT + channel] = static_cast<std::uint8_t>(glm::round(
                    result.areaBounds.x * m_imageDesc.data[result.indeces.x + channel] 
                    + result.areaBounds.y * m_imageDesc.data[result.indeces.y + channel] 
                    + result.areaBounds.z * m_imageDesc.data[result.indeces.z + channel] 
                    + result.areaBounds.w * m_imageDesc.data[result.indeces.w + channel]));
            }
        }

        
        std::lock_guard lock { m_taskMutex };
        m_textureQueue.push({{
            dstResolution.x,
            dstResolution.y,
            GL_TEXTURE_2D,
            GL_RGB,
            GL_RGB16,
            GL_UNSIGNED_BYTE,
            nullptr
        }, std::move(dstData), tab, gen});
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
    
    void editor_image_preview_window::draw_inspector(tab_type tab) {
        // TODO: calculate size, temporary fixed
        constexpr auto size = ImVec2(300.0f, 0.0f);

        if (ImGui::BeginChild("#EditorImagePreviewInspectorChild", size)) {
            ImGui::SliderFloat("Image Scaling", &m_imageScale, 0.5f, 100.0f);            
            switch (tab) {
                case tab_type::HSV: {
                    m_refreshImage = ImGui::SliderFloat("Hue", &m_additionalHSV.r, 0.0f, 359.0f);
                    m_refreshImage |= ImGui::SliderFloat("Saturation", &m_additionalHSV.g, 0.0f, 1.0f);
                    m_refreshImage |= ImGui::SliderFloat("Value", &m_additionalHSV.b, 0.0f, 1.0f);                
                    break;
                }
                case tab_type::RESIZE: {
                    ImGui::TextDisabled("Src Resolution, w: %i h: %i", m_imageDesc.width, m_imageDesc.height);
                    m_refreshImage = ImGui::InputScalarN("Dst Resolution", ImGuiDataType_::ImGuiDataType_U32, &m_dstResolution[0], 2);
                    break;   
                }        

                default: break; // Do nothing
            }
        }
        ImGui::EndChild();
    }

    void editor_image_preview_window::draw_images([[maybe_unused]] vision::graphics::gui& gui, std::span<vision::graphics::texture> pool) {
        if (ImGui::BeginChild("#EditorImagePreviewImagesChild")) {
            if (pool.empty()) {
                ImGui::Text("Generating...");
            } else {
                for (const auto& handle : pool) {
                    const auto windowSize = ImGui::GetWindowSize();
                    const auto ratio = windowSize.x / windowSize.y;

                    ImGui::Image(static_cast<ImTextureID>(handle.id()),
                        ImVec2 { 
                            m_imageScale * (static_cast<float>(handle.description().width) / ratio), 
                            m_imageScale * (static_cast<float>(handle.description().height) / ratio)
                        },
                        ImVec2 { 0.0f, 1.0f }, ImVec2 { 1.0f, 0.0f });  
                    ImGui::SameLine();
                    ImGui::Dummy({ 5.0f, 0.0f });
                    ImGui::SameLine();
                }
            }
        }

        ImGui::EndChild();
    }

    void editor_image_preview_window::draw_task1_tab_bar([[maybe_unused]] vision::graphics::gui& gui) {
        if (ImGui::BeginTabBar("#EditorPreviewWindowTabBarTask1")) {
            if (ImGui::BeginTabItem("RGB")) {
                draw_tab_content(gui, tab_type::RGB, &editor_image_preview_window::generate_rgb_textures);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("HSV")) {             
                draw_tab_content(gui, tab_type::HSV, &editor_image_preview_window::generate_hsv_texture, m_additionalHSV);                
                ImGui::EndTabItem();
            }
            
            if (ImGui::BeginTabItem("Image Resizing")) {
                draw_tab_content(gui, tab_type::RESIZE, &editor_image_preview_window::generate_resized_texture, m_dstResolution);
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
