#pragma once
#include <glm/glm.hpp>
#include <vector>
namespace vision::algorithms {
    static constexpr auto KERNEL_X = glm::mat3 {
        -1.0f, 0.0f, 1.0f,
        -2.0f, 0.0f, 2.0f,
        -1.0f, 0.0f, 1.0f
    };
    
    static constexpr auto KERNEL_Y = glm::mat3 {
        -1.0f, -2.0f, -1.0f,
        0.0f, 0.0f, 0.0f,
        1.0f, 2.0f, 1.0f
    }; 
    
    struct sobel_params {
        const std::vector<std::uint8_t>& src;
        glm::uvec2 srcResolution;
        std::uint32_t index;
    };

    inline glm::vec2 sobel(const sobel_params& params) {
        const auto pixelCoords = glm::uvec2 {
            static_cast<std::uint32_t>(params.index % params.srcResolution.x),
            static_cast<std::uint32_t>(params.index / params.srcResolution.x)
        };

        if (pixelCoords.x == 0 || pixelCoords.y == 0 ||
            pixelCoords.x + 1 >= params.srcResolution.x ||
            pixelCoords.y + 1 >= params.srcResolution.y) {
            return glm::vec2 { 0 };
        }

        auto pixel = [&params](glm::uvec2 coords) -> float {
            return static_cast<float>(params.src[coords.y * params.srcResolution.x + coords.x]);
        };
                       
        auto get_grad = [&params, pixel](const glm::mat3& kernel, glm::uvec2 coords) -> float {
            return kernel[0][0] * pixel({ coords.x - 1, coords.y - 1 }) +
                kernel[0][1] * pixel({ coords.x, coords.y - 1 }) +
                kernel[0][2] * pixel({ coords.x + 1, coords.y - 1 }) +
                // col 1
                kernel[1][0] * pixel({ coords.x - 1, coords.y }) +
                kernel[1][1] * pixel({ coords.x, coords.y }) +
                kernel[1][2] * pixel({ coords.x + 1, coords.y }) +
                // col 2
                kernel[2][0] * pixel({ coords.x - 1, coords.y + 1}) +
                kernel[2][1] * pixel({ coords.x, coords.y + 1 }) +
                kernel[2][2] * pixel({ coords.x + 1, coords.y + 1});            
        };

        return glm::vec2 { get_grad(KERNEL_X, pixelCoords), get_grad(KERNEL_Y, pixelCoords) };
    }
}