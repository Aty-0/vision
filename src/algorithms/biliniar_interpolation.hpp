#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <span>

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

    inline std::vector<std::uint8_t> resample_image_bilinear(std::span<std::uint8_t> srcData, glm::uvec2 srcResolution, glm::uvec2 dstResolution, std::uint32_t totalChannelCount) {
        const auto dstSize = static_cast<std::size_t>(dstResolution.x) * dstResolution.y;
        auto dstData = std::vector<std::uint8_t>(dstSize * totalChannelCount);
        for (std::size_t i = 0; i < dstSize; ++i) {
            const auto dstCoords = glm::uvec2 {
                static_cast<std::uint32_t>(i % dstResolution.x),
                static_cast<std::uint32_t>(i / dstResolution.x)
            };

            const auto result = algorithms::biliniar_interpolation({srcResolution, 
                dstResolution, 
                dstCoords, 
                totalChannelCount});

            for (std::uint32_t channel = 0; channel < totalChannelCount; ++channel) {
                dstData[i * totalChannelCount + channel] = static_cast<std::uint8_t>(glm::round(
                    result.areaBounds.x * srcData[result.indeces.x + channel] 
                    + result.areaBounds.y * srcData[result.indeces.y + channel] 
                    + result.areaBounds.z * srcData[result.indeces.z + channel] 
                    + result.areaBounds.w * srcData[result.indeces.w + channel]));
            }
        }
        return dstData;
    }
}