#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>

#include <core/singleton.hpp>

namespace vision::graphics {
    class renderer : public core::singleton<renderer> {
        public:
            void init();
            void clear();             
    };
}