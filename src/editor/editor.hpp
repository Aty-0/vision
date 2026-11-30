#pragma once 
#include <graphics/gui.hpp>
#include <core/singleton.hpp>

#include <memory>
#include <set>
#include <algorithm>
#include <string>
#include <ranges>

namespace vision::editor {
    struct editor_drawable_interface {
        virtual void render(vision::graphics::gui& gui) = 0;
    };

    struct editor_window : public editor_drawable_interface {
        editor_window() : m_flags(0),
            m_name("untitled_editor_window"), 
            m_disableVisibleToggle(true),
            m_visible(true) { }

        virtual void render(vision::graphics::gui& gui) final;

        [[nodiscard]] bool is_visible() const { return m_visible; }
        [[nodiscard]] ImGuiWindowFlags window_flags() const { return m_flags; }

        void set_visible(bool visible) { m_visible = visible; }
        void set_window_flags(ImGuiWindowFlags flags) { m_flags = flags; }
        void set_name(std::string_view name) { m_name = name; }
        protected:
            ImGuiWindowFlags m_flags;
            std::string m_name;
            bool m_disableVisibleToggle;
            bool m_visible;

            virtual void on_render([[maybe_unused]] vision::graphics::gui& gui) { }
    };

    inline void editor_window::render(vision::graphics::gui& gui) {
        if (!(m_visible && m_disableVisibleToggle))
            return;      
        const auto name = m_name.c_str();
        if (ImGui::Begin(name, m_disableVisibleToggle ? nullptr : &m_visible, m_flags)) {
            on_render(gui);
        }
        ImGui::End();
    }

    class editor : public vision::core::singleton<editor> {
        public:
            editor();
            ~editor();

            void render(vision::graphics::gui& gui);

            template<typename T>
            [[nodiscard]] std::shared_ptr<T> get() const;
        private:
            std::set<std::shared_ptr<editor_drawable_interface>> m_windows;
    };

    template<typename T>
    inline std::shared_ptr<T> editor::get() const {
        const auto it = std::ranges::find_if(m_windows, [](const std::shared_ptr<editor_drawable_interface>& draw) {
            return typeid(*draw) == typeid(T);
        });
                        
        return it != m_windows.end() ? std::static_pointer_cast<T>(*it) : nullptr;
    }  
}