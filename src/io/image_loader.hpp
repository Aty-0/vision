#pragma once
#include <cstdint>
#include <vector>
#include <optional>
#include <string_view>
#include <array>

namespace vision::io {
    struct image_info {
        std::int32_t width;
        std::int32_t height;
        std::int32_t channels;
        std::vector<std::uint8_t> data;
    };
    
    class image_loader {
        public:
            static constexpr auto SUPPORTED_EXTENSION = std::array<std::string_view, 4> {
                ".png",
                ".jpg",
                ".bmp",
                ".tga",
            };

            [[nodiscard]] static std::optional<image_info> load(std::string_view path);
    };
}