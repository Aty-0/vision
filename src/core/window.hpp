#pragma once
#include <core/singleton.hpp>
#include <core/logger.hpp>
#include <core/function.hpp>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include <cstdint>
#include <string>

namespace vision::core {
    class window : public singleton<window> {
        public:
            window();
            ~window() = default;

            void create(std::string_view name);
            
            void destroy();
            void swap_and_pool();

            void set_vsync(bool vsync);
            [[nodiscard]] bool should_close() const;

            [[nodiscard]] GLFWwindow& handle() const;
            [[nodiscard]] bool vsync() const;
            [[nodiscard]] std::uint32_t width() const;
            [[nodiscard]] std::uint32_t height() const;

        private:
            void create_window(std::uint32_t w, std::uint32_t h, 
                std::uint32_t x, std::uint32_t y, std::string_view name);

            [[nodiscard]] glm::ivec2 monitor_resolution(); 
            [[nodiscard]] bool initialize_glfw() const; 

            GLFWwindow* m_windowHandle;
            bool m_vsync;
            std::uint32_t m_width;
            std::uint32_t m_height;

            static void error_callback(std::int32_t code, const char* text);
            static void on_key_input_callback(GLFWwindow* window, std::int32_t key, std::int32_t scancode, std::int32_t action, std::int32_t mods);
            static void on_window_size_change_callback([[maybe_unused]] GLFWwindow* window, std::int32_t w, std::int32_t h);
            static void on_window_position_change_callback([[maybe_unused]] GLFWwindow* window, std::int32_t x, std::int32_t y);
            static void on_mouse_move_callback([[maybe_unused]] GLFWwindow* window, double x, double y);
            static void on_mouse_scroll_callback([[maybe_unused]] GLFWwindow* window, double x, double y);

        public:
            function<void(const glm::ivec2&)> on_window_size_change;
            function<void(const glm::ivec2&)> on_window_position_change;
            function<void(const glm::vec2&)> on_mouse_move;
            function<void(const glm::vec2&)> on_mouse_scroll;

            function<void(std::int32_t, std::int32_t, std::int32_t, std::int32_t)> on_key_input;
    };

    inline window::window() : 
        m_windowHandle { nullptr }, 
        m_vsync { true } { }

    inline GLFWwindow& window::handle() const { 
        return *m_windowHandle; 
    }

    inline bool window::vsync() const { 
        return m_vsync; 
    }

    inline std::uint32_t window::width() const {
        return m_width;
    }
    
    inline std::uint32_t window::height() const {
        return m_height;
    }

    inline void window::on_window_position_change_callback([[maybe_unused]] GLFWwindow* window, std::int32_t x, std::int32_t y) {
        static auto& windowInstance = window::instance();
        auto& callback = windowInstance.on_window_position_change;
        if (!callback.empty()) {
            callback({ x, y });
        }
    }

    inline void window::on_window_size_change_callback([[maybe_unused]] GLFWwindow* window, std::int32_t w, std::int32_t h) {
        static auto& windowInstance = window::instance();
        auto& callback = windowInstance.on_window_size_change;
        if (!callback.empty()) {
            callback({ w, h });        
        }
    } 

    inline void window::error_callback(std::int32_t code, const char* text) {
        VISION_ERROR("glfw error: {} {}", code, text);
    } 
    
    inline void window::on_key_input_callback([[maybe_unused]] GLFWwindow* window, std::int32_t key, std::int32_t scancode, std::int32_t action, std::int32_t mods) {
        static auto& windowInstance = window::instance();
        auto& callback = windowInstance.on_key_input;
        if (!callback.empty()) {
            callback(key, scancode, action, mods);
        }
    }

    inline void window::on_mouse_move_callback([[maybe_unused]] GLFWwindow* window, double x, double y) {
        static auto& windowInstance = window::instance();
        auto& callback = windowInstance.on_mouse_move;
        if (!callback.empty()) {
            callback({ static_cast<float>(x), static_cast<float>(y) });
        }
    }

    inline void window::on_mouse_scroll_callback([[maybe_unused]] GLFWwindow* window, double x, double y) {
        static auto& windowInstance = window::instance();
        auto& callback = windowInstance.on_mouse_scroll;
        if (!callback.empty()) {
            callback({ static_cast<float>(x), static_cast<float>(y) });
        }
    }

    inline bool window::should_close() const {
        return glfwWindowShouldClose(m_windowHandle);
    }

    inline bool window::initialize_glfw() const {
        return glfwInit();
    }
    
    inline void window::destroy() {
        VISION_DEBUG("Destroy window");
        glfwTerminate();
        m_windowHandle = nullptr;
    }
    
    inline void window::create(std::string_view name) {
        VISION_ASSERT(m_windowHandle == nullptr, "Window already exists!");
        VISION_ASSERT(initialize_glfw(), "GLFW initialization is failed");

        glfwSetErrorCallback(*error_callback);
        
        const auto monitorRes = monitor_resolution();
        const auto windowRes = glm::uvec2 { static_cast<std::uint32_t>(monitorRes.x / 1.5f), 
            static_cast<std::uint32_t>(monitorRes.y / 1.5f)};
        const auto windowPos = glm::uvec2 { (monitorRes.x - windowRes.x) / 2, (monitorRes.y - windowRes.y) / 2 };
        create_window(windowRes.x, windowRes.y, windowPos.x, windowPos.y, name);
        
        glfwSetWindowPosCallback(m_windowHandle, *on_window_position_change_callback);
        glfwSetWindowSizeCallback(m_windowHandle, *on_window_size_change_callback);
        glfwSetKeyCallback(m_windowHandle, *on_key_input_callback);
        glfwSetCursorPosCallback(m_windowHandle, *on_mouse_move_callback);
        glfwSetScrollCallback(m_windowHandle, *on_mouse_scroll_callback);
    }

    inline void window::create_window(std::uint32_t w, std::uint32_t h, std::uint32_t x, std::uint32_t y, std::string_view name) {
        VISION_DEBUG("Create window w:{} h:{} x:{} y:{} name:{}", w, h, x, y, name);
        m_windowHandle = glfwCreateWindow(w, h, name.data(), nullptr, nullptr);
        if (m_windowHandle == nullptr) {
            destroy();
            VISION_FATAL("Something wrong with window creation...");
            return;
        }
        
        m_width = w;
        m_height = h;
        
        glfwSetWindowPos(m_windowHandle, x, y);
        glfwMakeContextCurrent(m_windowHandle);
        set_vsync(m_vsync);
    }

    inline glm::ivec2 window::monitor_resolution() {
        static constexpr auto DEFAULT_MONITOR_RESOLUTION = glm::ivec2 { 1280, 768 };

        const auto primary = glfwGetPrimaryMonitor();
        if (primary == nullptr) {
            return DEFAULT_MONITOR_RESOLUTION;
        }
        
        const auto mode = glfwGetVideoMode(primary);
        return { mode->width, mode->height };
    }

    inline void window::swap_and_pool() {
        glfwSwapBuffers(m_windowHandle);
        glfwPollEvents();
    }

    inline void window::set_vsync(bool vsync) {
        m_vsync = vsync;
        glfwSwapInterval(static_cast<std::int32_t>(m_vsync));
    }

}