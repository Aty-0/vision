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
        virtual void render_menu_bar_button(vision::graphics::gui& gui) = 0;
    };

    struct editor_window : public editor_drawable_interface {
        editor_window() : m_flags(0),
            m_name("untitled_editor_window"), 
            m_disableVisibleToggle(true),
            m_visible(true),
            m_iconName(/*ICON_FA_WAVE_SQUARE*/), // TODO: restore it or remove
            m_iconDesc() { }

        virtual void render(vision::graphics::gui& gui) final;
        virtual void render_menu_bar_button(vision::graphics::gui& gui) final;

        [[nodiscard]] bool is_visible() const { return m_visible; }
        [[nodiscard]] ImGuiWindowFlags window_flags() const { return m_flags; }

        void set_visible(bool visible) { m_visible = visible; }
        void set_window_flags(ImGuiWindowFlags flags) { m_flags = flags; }
        void set_name(std::string_view name) { m_name = name; }
        void set_icon_name(std::string_view name) { m_iconName = name; }
        void set_icon_desc(std::string_view desc) { m_iconDesc = desc; }

        protected:
            ImGuiWindowFlags m_flags;
            std::string m_name;
            bool m_disableVisibleToggle;
            bool m_visible;

            std::string m_iconName;
            std::string m_iconDesc;

            virtual void on_render([[maybe_unused]] vision::graphics::gui& gui) { }
    };


    // TODO: restore it or remove
    inline void editor_window::render_menu_bar_button(vision::graphics::gui& gui) {
        if (!m_disableVisibleToggle) {
            return;
        }
        auto active = m_visible;
        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        }

        //ImGui::PushFont(&gui.getIconFont());
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2, 2));
        if (ImGui::Button((m_iconName + "##" + m_name).c_str())) {
            set_visible(!m_visible);
        }
        ImGui::PopStyleVar();
        //ImGui::PopFont();
        
        if (active) {
            ImGui::PopStyleColor(2);
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip(m_iconDesc.empty() ? (m_name + " TODO: Make Desc").c_str() : m_iconDesc.c_str());
        }
    }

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
            void render_menu_bar_buttons(vision::graphics::gui& gui);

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