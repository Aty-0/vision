#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <io/image_loader.hpp>
#include <filesystem>
#include <algorithm>
#include <core/logger.hpp>

namespace vision::io {
    std::optional<image_info> image_loader::load(std::string_view path) {
        VISION_DEBUG("load image {}", path);
        auto filePath = std::filesystem::path(path);
        auto isFileExists = std::filesystem::exists(filePath);
        auto isSupportedExtension = std::ranges::find(SUPPORTED_EXTENSION, filePath.extension()) != SUPPORTED_EXTENSION.end();
        auto isFolder = std::filesystem::is_directory(filePath);
        if (!isFileExists || 
            !isSupportedExtension ||
            isFolder) {
                VISION_ERROR("Failed to load image: {}. File does not exist ({}), is not a supported extension ({}) or is a folder ({}).", path, isFileExists, isSupportedExtension, isFolder);
            return std::nullopt;
        } 
        auto info = image_info { };
        
        stbi_set_flip_vertically_on_load(true);
        auto* data = stbi_load(path.data(), &info.width, &info.height, &info.channels, 0);
        if (!data) {
            VISION_ERROR("stbi_load: failed to load image in stbi");
            return std::nullopt;
        }
        auto imageData = std::vector<std::uint8_t>(data, data + (info.width * info.height * info.channels));
        stbi_image_free(data);
        
        info.data = std::move(imageData);
        return info;
    }
}