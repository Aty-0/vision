#pragma once
#include <graphics\renderer.hpp>

namespace vision::graphics {
    class texture {
        public:
        struct desc {
            std::uint32_t width;
            std::uint32_t height;
            GLenum target;
            GLenum format;
            GLenum internalFormat;
            GLenum type;
            bool generateMipmap;
            void* data;
        };
        
        texture() = default;
        ~texture() = default;

        void create(const texture::desc& desc);
        [[nodiscard]] std::uint32_t id() const;
        [[nodiscard]] const texture::desc& description() const;

        private:
            texture::desc m_desc;
            std::uint32_t m_id;
    };

    inline const texture::desc& texture::description() const { return m_desc; }

    inline std::uint32_t texture::id() const { return m_id; }

    inline void texture::create(const texture::desc& desc) {
        glGenTextures(1, &m_id);
        const auto target = static_cast<GLenum>(desc.target);
        glBindTexture(target, m_id);
        
        glTexImage2D(target, 0, static_cast<GLenum>(desc.internalFormat), 
            desc.width, desc.height, 0, static_cast<GLenum>(desc.format), 
            static_cast<GLenum>(desc.type), desc.data);
        
        glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        if (desc.generateMipmap) {
            glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glGenerateMipmap(target);
        } else {
            glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        }
        
        glBindTexture(target, 0);
        m_desc = desc;
    }
}