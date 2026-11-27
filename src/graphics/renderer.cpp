#include <graphics/renderer.hpp>
#include <core/logger.hpp>

namespace vision::graphics {
    static constexpr glm::vec4 CLEAR_COLOR = { 0.0f, 0.0f, 0.0f, 1.0f };

    void renderer::init() {
        const auto initStatus = glewInit();
        if (initStatus != GLEW_OK) {
            const auto errStr = std::string_view(reinterpret_cast<const char*>(glewGetErrorString(initStatus)));
            VISION_FATAL("GLEW initialization failed! {}", errStr);
        }
    }

    void renderer::clear() {
        glClear(GL_COLOR_BUFFER_BIT);
        glClearColor(CLEAR_COLOR.r, CLEAR_COLOR.g, CLEAR_COLOR.b, CLEAR_COLOR.a);
    }
}