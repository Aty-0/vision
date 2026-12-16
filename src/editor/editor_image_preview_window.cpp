#include <editor/editor_image_preview_window.hpp>
#include <graphics/renderer.hpp>
#include <core/logger.hpp>
#include <core/function.hpp>
#include <algorithms/convert_hsv.hpp>
#include <algorithms/biliniar_interpolation.hpp>
#include <algorithms/mse.hpp>
#include <algorithms/srgb.hpp>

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
        m_msePool { },
        m_additionalHSV { 0 },
        m_dstResolution { 0 },
        m_useLuminanceFormula { false },
        m_imagePreviewOffset { 0, 0 } {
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

        m_dstResolution = { m_imageDesc.width, m_imageDesc.height };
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
        auto dst = std::vector<std::uint8_t>(size * CHANNEL_COUNT);

        for (std::size_t i = 0; i < size; ++i) {
            auto initialRgb = glm::vec3 { 
                m_imageDesc.data[i * CHANNEL_COUNT + 0],
                m_imageDesc.data[i * CHANNEL_COUNT + 1],
                m_imageDesc.data[i * CHANNEL_COUNT + 2] 
            };

            auto hsv = algorithms::convert_rgb_to_hsv({ initialRgb.r, initialRgb.g, initialRgb.b });            
            auto convertedRgb = glm::clamp(algorithms::convert_hsv_to_rgb({ hsv.r + addHsv.r, hsv.g + addHsv.g, hsv.b + addHsv.b }), 0.0f, 1.0f);            
            dst[i * CHANNEL_COUNT + 0] = static_cast<std::uint8_t>(glm::round(convertedRgb.r * 255.0f));
            dst[i * CHANNEL_COUNT + 1] = static_cast<std::uint8_t>(glm::round(convertedRgb.g * 255.0f));
            dst[i * CHANNEL_COUNT + 2] = static_cast<std::uint8_t>(glm::round(convertedRgb.b * 255.0f));
        }
        
        m_msePool[tab_index(tab)] = algorithms::mse({
            m_imageDesc.data,
            { m_imageDesc.width, m_imageDesc.height },
            CHANNEL_COUNT
        }, dst);

        std::lock_guard lock { m_taskMutex };
        m_textureQueue.push({{
            static_cast<std::uint32_t>(m_imageDesc.width),
            static_cast<std::uint32_t>(m_imageDesc.height),
            GL_TEXTURE_2D,
            GL_RGB,
            GL_RGB8,
            GL_UNSIGNED_BYTE,
            nullptr
        }, std::move(dst), tab, gen});            
    }

    void editor_image_preview_window::generate_resized_texture(tab_type tab, glm::uvec2 dstResolution) {
        static constexpr auto CHANNEL_COUNT = 3;
        const auto gen = m_generation.load();
        const auto srcResolution = glm::uvec2 { m_imageDesc.width, m_imageDesc.height };        
        
        auto dstData = algorithms::resample_image_bilinear(m_imageDesc.data, srcResolution, dstResolution, CHANNEL_COUNT);

        // calculate mse by reverting distination image to source 
        m_msePool[tab_index(tab)] = algorithms::mse({ 
            m_imageDesc.data,
            srcResolution,
            CHANNEL_COUNT
        }, [&]() -> std::vector<std::uint8_t> {            
            return algorithms::resample_image_bilinear(dstData, dstResolution, srcResolution, CHANNEL_COUNT);
        });

        std::lock_guard lock { m_taskMutex };
        m_textureQueue.push({{
            dstResolution.x,
            dstResolution.y,
            GL_TEXTURE_2D,
            GL_RGB,
            GL_RGB8,
            GL_UNSIGNED_BYTE,
            nullptr
        }, std::move(dstData), tab, gen});
    }
    
    void editor_image_preview_window::generate_grayscale_texture(tab_type tab, bool useLuminanceFormula) {
        const auto gen = m_generation.load();
        static constexpr auto SRC_CHANNEL_COUNT = 3;
        const auto size = static_cast<std::size_t>(m_imageDesc.width) * m_imageDesc.height;

        auto create_grayscale_texture = [&]() -> std::vector<std::uint8_t> {
            auto dst = std::vector<std::uint8_t>(size * SRC_CHANNEL_COUNT);

            if (!useLuminanceFormula) {
                for (std::size_t i = 0; i < size; ++i) {
                    const auto idx = i * SRC_CHANNEL_COUNT;
                    const auto lin = algorithms::srgb_to_linear({
                        m_imageDesc.data[idx + 0],
                        m_imageDesc.data[idx + 1],
                        m_imageDesc.data[idx + 2]
                    });

                    const auto grayLin = (lin.r + lin.g + lin.b) / 3.0f;
                    const auto graySrgb = algorithms::linear_to_srgb(glm::vec3 { grayLin });

                    dst[idx + 0] = graySrgb.r;
                    dst[idx + 1] = graySrgb.g;
                    dst[idx + 2] = graySrgb.b;
                }
            } else {
                for (std::size_t i = 0; i < size; ++i) {
                    const auto idx = i * SRC_CHANNEL_COUNT;
                    const auto lin = algorithms::srgb_to_linear({
                        m_imageDesc.data[idx + 0],
                        m_imageDesc.data[idx + 1],
                        m_imageDesc.data[idx + 2]
                    });

                    const auto grayLin = 0.2126f * lin.r + 0.7152f * lin.g + 0.0722f * lin.b;
                    const auto graySrgb = algorithms::linear_to_srgb(glm::vec3 { grayLin });

                    dst[idx + 0] = graySrgb.r;
                    dst[idx + 1] = graySrgb.g;
                    dst[idx + 2] = graySrgb.b;
                }
            }

            return dst;
        };

        auto dst = create_grayscale_texture();

        // calculate mse by reverting destination image to source
        m_msePool[tab_index(tab)] = algorithms::mse({
            m_imageDesc.data,
            { m_imageDesc.width, m_imageDesc.height },
            SRC_CHANNEL_COUNT
        }, [&]() -> std::vector<std::uint8_t> {
            return create_grayscale_texture();
        });

        std::lock_guard lock { m_taskMutex };
        m_textureQueue.push({{
            static_cast<std::uint32_t>(m_imageDesc.width),
            static_cast<std::uint32_t>(m_imageDesc.height),
            GL_TEXTURE_2D,
            GL_RGB,
            GL_RGB8,
            GL_UNSIGNED_BYTE,
            nullptr
        }, std::move(dst), tab, gen});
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
                GL_RGB8,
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

            auto texture = std::make_unique<graphics::texture>();
            pending.desc.data = reinterpret_cast<std::uint8_t*>(pending.data.data());            
            texture->create(pending.desc);

            const auto index = tab_index(pending.tab);
            m_tabTexturesPool[index].push_back(std::move(texture));
            m_isGenerating[index] = false;
        }
    }
    
    void editor_image_preview_window::draw_inspector(tab_type tab) {
        // TODO: calculate size, temporary fixed
        constexpr auto size = ImVec2(450.0f, 0.0f);

        if (ImGui::BeginChild("#EditorImagePreviewInspectorChild", size)) {
            // TODO: not sure 
            if (tab != tab_type::RGB) {
                ImGui::TextDisabled("mse: %f", m_msePool[tab_index(tab)]);
            }

            ImGui::SliderFloat("Image Scaling", &m_imageScale, 0.5f, 100.0f);
            if (ImGui::Button("Reset preview position")) {
                m_imagePreviewOffset =  { 0, 0 };
            }            

            switch (tab) {
                case tab_type::HSV: {
                    m_refreshImage = ImGui::SliderFloat("Hue", &m_additionalHSV.r, 0.0f, 359.0f);
                    m_refreshImage |= ImGui::SliderFloat("Saturation", &m_additionalHSV.g, 0.0f, 1.0f);
                    m_refreshImage |= ImGui::SliderFloat("Value", &m_additionalHSV.b, 0.0f, 1.0f);                
                    break;
                }
                case tab_type::GRAYSCALE: {
                    m_refreshImage = ImGui::Checkbox("Use Luminance Formula", &m_useLuminanceFormula);
                    break;
                }
                case tab_type::RESIZE: {
                    ImGui::TextDisabled("Src Resolution, w: %i h: %i", m_imageDesc.width, m_imageDesc.height);
                    
                    if (ImGui::Button("2x")) {
                        m_dstResolution = glm::uvec2 { m_imageDesc.width * 2, m_imageDesc.height * 2 };
                        m_refreshImage = true;
                    }
                    
                    ImGui::SameLine();

                    if (ImGui::Button("1x")) {
                        m_dstResolution = glm::uvec2 { m_imageDesc.width, m_imageDesc.height };
                        m_refreshImage = true;
                    }
                    
                    ImGui::SameLine();
                    
                    if (ImGui::Button("0.5x")) {
                        m_dstResolution = glm::uvec2 { 
                            static_cast<std::uint32_t>(glm::round(m_imageDesc.width * 0.5f)), 
                            static_cast<std::uint32_t>(glm::round(m_imageDesc.height * 0.5f)) };

                        m_refreshImage = true;
                    }


                    m_refreshImage |= ImGui::InputScalarN("Dst Resolution", ImGuiDataType_::ImGuiDataType_U32, &m_dstResolution[0], 2);
                    break;   
                }        

                default: break; // Do nothing
            }
        }
        ImGui::EndChild();
    }

    void editor_image_preview_window::draw_images([[maybe_unused]] vision::graphics::gui& gui, std::span<std::unique_ptr<graphics::texture>> pool) {
        static constexpr auto DRAG_MOUSE_BUTTON = ImGuiMouseButton_::ImGuiMouseButton_Left;
        static constexpr auto ZERO_SIZE = ImVec2 { 0, 0 };
        static constexpr auto CHILD_FLAGS = ImGuiChildFlags_::ImGuiChildFlags_Borders;
        static constexpr auto WINDOW_FLAGS = ImGuiWindowFlags_::ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_::ImGuiWindowFlags_NoScrollWithMouse;
        
        bool hovered = false;
        if (ImGui::BeginChild("#EditorImagePreviewImagesChild", ZERO_SIZE, CHILD_FLAGS, WINDOW_FLAGS)) {
            if (pool.empty()) {
                ImGui::Text("Generating...");
            } else {
                ImGui::SetCursorPos(m_imagePreviewOffset);
                for (const auto& handle : pool) {
                    if (!handle) {
                        VISION_ERROR("invalid handle in pool");
                        continue;
                    }
                    
                    const auto windowSize = ImGui::GetWindowSize();
                    const auto ratio = windowSize.x / windowSize.y;

                    ImGui::Image(static_cast<ImTextureID>(handle->id()),
                        ImVec2 { 
                            m_imageScale * (static_cast<float>(handle->description().width) / ratio), 
                            m_imageScale * (static_cast<float>(handle->description().height) / ratio)
                        },
                        ImVec2 { 0.0f, 1.0f }, ImVec2 { 1.0f, 0.0f });
                    hovered |= ImGui::IsItemHovered();  
                    ImGui::SameLine();
                    ImGui::Dummy({ 5.0f, 0.0f });
                    ImGui::SameLine();
                }
            }
            
            const auto& io = ImGui::GetIO();
            if (hovered && ImGui::IsMouseDragging(DRAG_MOUSE_BUTTON)) {
                auto delta = io.MouseDelta;
                m_imagePreviewOffset.x += delta.x;
                m_imagePreviewOffset.y += delta.y;           
            }

            static constexpr auto PRECESSION = 0.1f;
            auto wheel = io.MouseWheel;
            if (hovered && wheel != 0) {
                auto oldScale = m_imageScale;
                m_imageScale = glm::clamp(m_imageScale * (1.0f + wheel * PRECESSION), 0.5f, 100.0f);
    
                // cursor position relative to the image's current top-left corner
                auto winPos   = ImGui::GetWindowPos();
                auto mousePos = ImGui::GetMousePos();
                auto relMouse = ImVec2 {
                    mousePos.x - (winPos.x + m_imagePreviewOffset.x),
                    mousePos.y - (winPos.y + m_imagePreviewOffset.y)
                };
                // shift m_imagePreviewOffset so the point under the cursor doesn't move
                auto scaleRatio = m_imageScale / oldScale;
                m_imagePreviewOffset.x -= relMouse.x * (scaleRatio - 1.0f);
                m_imagePreviewOffset.y -= relMouse.y * (scaleRatio - 1.0f);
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
            
            if (ImGui::BeginTabItem("Grayscale")) {
                draw_tab_content(gui, tab_type::GRAYSCALE, &editor_image_preview_window::generate_grayscale_texture, m_useLuminanceFormula);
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

    void editor_image_preview_window::draw_task4_tab_bar([[maybe_unused]] graphics::gui& gui) {
        if (ImGui::BeginTabBar("#EditorPreviewWindowTabBarTask4")) {
            if (ImGui::BeginTabItem("Harris's angle detector")) {
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Descriptor")) {
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Matching")) {
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Homography")) {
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

            if (ImGui::BeginTabItem("Task4")) {
                draw_task4_tab_bar(gui);
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        // waiting for new texture 
        update_texture_queue();
    }       
} 
