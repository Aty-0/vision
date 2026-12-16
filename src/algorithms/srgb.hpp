#pragma once
#include <glm/glm.hpp>

namespace vision::algorithms {
    inline glm::vec3 srgb_to_linear(glm::u8vec3 srgb) {
        auto c = glm::vec3 { srgb }/ 255.0f;
        auto lo = c / 12.92f;
        auto hi = glm::pow((c + 0.055f) / 1.055f, glm::vec3(2.4f));
        return glm::mix(lo, hi, glm::greaterThan(c, glm::vec3(0.04045f)));
    }

    inline glm::u8vec3 linear_to_srgb(glm::vec3 lin) {
        lin = glm::clamp(lin, 0.0f, 1.0f);
        auto lo = lin * 12.92f;
        auto hi = 1.055f * glm::pow(lin, glm::vec3(1.0f / 2.4f)) - 0.055f;
        auto s = glm::mix(lo, hi, glm::greaterThan(lin, glm::vec3(0.0031308f)));
        s = glm::clamp(s, 0.0f, 1.0f);
        return glm::u8vec3 { glm::round(s * 255.0f) };
    }
}