#pragma once
#include <glm/glm.hpp>
#include <vector>
#include <span>
#include <core/logger.hpp>
#include <concepts>

namespace vision::algorithms {
    struct mse_params {
        const std::vector<std::uint8_t>& src;        
        glm::uvec2 srcRes;
        std::uint32_t totalChannels;
    };
    
    inline float mse(const mse_params& params, std::span<std::uint8_t> dst) {
        VISION_ASSERT(params.src.size() == dst.size(), "size of distination image is not equal with source image");

        const auto size = static_cast<std::size_t>(params.srcRes.x) * params.srcRes.y;                        
        auto squaredDiff = 0.0f;
        for (std::size_t i = 0; i < size; ++i) {
            for (std::uint32_t channel = 0; channel < params.totalChannels; ++channel) {
                const std::size_t index = i * params.totalChannels + channel;     
                squaredDiff += static_cast<float>(glm::pow(params.src[index] - dst[index], 2));
            }
        }
        return (1.0f / static_cast<float>(params.srcRes.x * params.srcRes.y * params.totalChannels)) * squaredDiff;
    } 

    // this method calculate mean squared error by source and reconstructed image,
    // reconstructed image you need to make yourself by making a functions which can make reconstructed image
    template <typename Func> 
    requires std::invocable<Func> &&
    std::same_as<std::invoke_result_t<Func>,std::vector<std::uint8_t>>     
    inline float mse(const mse_params& params, Func&& reconstruct) {    
        auto reconstructed = reconstruct();
        return mse(params, reconstructed);
    }
}