#pragma once
#include <glm/glm.hpp>

namespace vision::algorithms {
    struct biliniar_interpolation_result {
        glm::uvec4 indeces;
        glm::vec4 areaBounds;
    };

    struct biliniar_interpolation_params {
        glm::uvec2 srcRes; 
        glm::uvec2 dstRes;
        glm::uvec2 dstCoords; 
        std::uint32_t totalChannelsCount;
    };

    inline biliniar_interpolation_result biliniar_interpolation(const biliniar_interpolation_params& params) {
            // build a sample coords
            auto sampleCoords = glm::vec2 {
                (static_cast<float>(params.dstCoords.x) + 0.5f) * static_cast<float>(params.srcRes.x) / static_cast<float>(params.dstRes.x) - 0.5f,
                (static_cast<float>(params.dstCoords.y) + 0.5f) * static_cast<float>(params.srcRes.y) / static_cast<float>(params.dstRes.y) - 0.5f
            };
            sampleCoords = glm::clamp(sampleCoords, glm::vec2 { 0.0f }, glm::vec2 { params.srcRes.x - 1, params.srcRes.y - 1 });
            const auto x1 = static_cast<std::size_t>(sampleCoords.x);
            const auto y1 = static_cast<std::size_t>(sampleCoords.y);
            const auto x2 = glm::min(x1 + 1, static_cast<std::size_t>(params.srcRes.x - 1));
            const auto y2 = glm::min(y1 + 1, static_cast<std::size_t>(params.srcRes.y - 1));
            
            const auto fracOffset = glm::vec2 {
                sampleCoords.x - x1, // a
                sampleCoords.y - y1 // b
            };
            
            const auto areaWeight = glm::vec4 {
                (1 - fracOffset.x) * (1 - fracOffset.y), // 1.1
                fracOffset.x * (1 - fracOffset.y), // 2.1
                (1 - fracOffset.x) * fracOffset.y, // 1.2
                fracOffset.x * fracOffset.y, // 2.2
            };
            const auto indeces = glm::uvec4 { 
                (y1 * params.srcRes.x + x1) * params.totalChannelsCount,
                (y1 * params.srcRes.x + x2) * params.totalChannelsCount,
                (y2 * params.srcRes.x + x1) * params.totalChannelsCount,
                (y2 * params.srcRes.x + x2) * params.totalChannelsCount,
            };

            return biliniar_interpolation_result {
                indeces,
                areaWeight
            };
    };
}