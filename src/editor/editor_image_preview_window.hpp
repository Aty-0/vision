#pragma once 
#include <editor/editor.hpp>
#include <graphics/texture.hpp>
#include <functional>

#include <cstdint>
#include <vector>
#include <array>
#include <span>
#include <queue>

#include <io/image_loader.hpp>

#include <thread>
#include <condition_variable>
#include <mutex>
#include <memory>

namespace vision::editor {
    struct editor_image_preview_window : public editor_window {
        enum class tab_type {
            RGB = 0,
            HSV,
            GRAYSCALE,
            RESIZE,
            HARRIS,
            MATCHING,
            HOMOGRAPHY,

            COUNT,
        };

        editor_image_preview_window();
        virtual void on_render(graphics::gui& gui);

        void set_image_data(io::image_info&& desc);
        
        private:
            // clear textures and queues, etc
            void clear();
            // thread wait for new tasks 
            void wait_for_tasks(std::stop_token stopToken);
            // wait texture desc from thread then create it on main thread, because opengl is singlethreaded
            void update_texture_queue();
            
            void draw_inspector(tab_type tab);
            // draw texture pool
            void draw_images([[maybe_unused]] graphics::gui& gui, std::span<std::unique_ptr<graphics::texture>> pool);
    
            void generate_rgb_textures(tab_type tab);
            void generate_grayscale_texture(tab_type tab, bool useLuminanceFormula);
            void generate_hsv_texture(tab_type tab, glm::vec3 hsv);
            void generate_resized_texture(tab_type tab, glm::uvec2 dstResolution);

            void draw_task1_tab_bar([[maybe_unused]] graphics::gui& gui);
            void draw_task4_tab_bar([[maybe_unused]] graphics::gui& gui);

            template <typename T, typename... Args>
            void draw_tab_content([[maybe_unused]] graphics::gui& gui, tab_type tab, T&& func, Args&&... args);

            
            static constexpr auto TAB_COUNT = static_cast<std::size_t>(tab_type::COUNT);
            constexpr std::size_t tab_index(tab_type tab) const { return static_cast<std::size_t>(tab); }

            struct pending_texture_desc {
                graphics::texture::desc desc;
                std::vector<std::uint8_t> data;    
                tab_type tab;
                std::uint64_t gen;
            };

            tab_type m_currentTab;
            io::image_info m_imageDesc;        

            std::queue<pending_texture_desc> m_textureQueue;
            std::array<std::vector<std::unique_ptr<graphics::texture>>, TAB_COUNT> m_tabTexturesPool;
            // meh kinda stupid, but works
            std::array<bool, TAB_COUNT> m_isGenerating;
            std::atomic<std::uint64_t> m_generation;

            std::mutex m_taskMutex;
            std::condition_variable_any m_taskCV;            
            std::queue<std::function<void()>> m_tasks;
    
            std::jthread m_taskThread;
            
            // --------------------------------
            // inspector params
            // --------------------------------
            bool m_refreshImage;
            float m_imageScale;
            std::array<float, TAB_COUNT> m_msePool;
            // task 1: hsv
            glm::vec3 m_additionalHSV;
            // task 1: scaling
            glm::uvec2 m_dstResolution;
            // task 1: grayscale
            bool m_useLuminanceFormula;

            ImVec2 m_imagePreviewOffset;
    };

    template <typename Func, typename... Args>
    void editor_image_preview_window::draw_tab_content([[maybe_unused]] graphics::gui& gui, tab_type tab, Func&& func, Args&&... args) {
        // actully can be used by any type of tab, so that's a good place for image refreshing 
        if (m_refreshImage) {
            clear();
            // drawing inspector to avoid a sticky interaction with ui
            draw_inspector(tab);
            // draw images with empty pool to avoid flickering 
            ImGui::SameLine();
            draw_images(gui, { });

            return;
        }

        const auto index = tab_index(tab);
        auto& pool = m_tabTexturesPool[index];
        // run generator functions
        if (pool.empty() && !m_imageDesc.data.empty() && !m_isGenerating[index]) {
            m_isGenerating[index] = true;
            // push generator function to task pool
            std::lock_guard lock { m_taskMutex }; 
            m_tasks.push([this, tab, func = std::forward<Func>(func), ...args = std::forward<Args>(args)]() mutable {
                std::invoke(std::move(func), this, tab, std::move(args)...);
            });

            m_taskCV.notify_one();
        }
        
        draw_inspector(tab);
        ImGui::SameLine();
        draw_images(gui, pool);
    }
}