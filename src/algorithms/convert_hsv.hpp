#pragma once
#include <glm/glm.hpp>
#include <core/logger.hpp>

namespace vision::algorithms {
    static glm::vec3 convert_hsv_to_rgb(glm::vec3 hsv) {        
        // clamp hsv vector to hsv range
        hsv.r = glm::clamp(hsv.r, 0.0f, 359.0f);
        hsv.g = glm::clamp(hsv.g, 0.0f, 1.0f);
        hsv.b = glm::clamp(hsv.b, 0.0f, 1.0f);

        auto c = hsv.b * hsv.g;
        // unwrap hue        
        auto x = c * (1.0f - glm::abs(glm::mod(hsv.r / 60.0f, 2.0f) - 1.0f));
        auto m = hsv.b - c;

        auto cleanRgb = glm::vec3 { 0 };
        if (hsv.r >= 0 && hsv.r < 60) {
            cleanRgb = glm::vec3 { c, x, 0 };
        } else if (hsv.r >= 60 && hsv.r < 120) {
            cleanRgb = glm::vec3 { x, c, 0 };            
        } else if (hsv.r >= 120 && hsv.r < 180) {
            cleanRgb = glm::vec3 { 0, c, x };                        
        } else if (hsv.r >= 180 && hsv.r < 240) {
            cleanRgb = glm::vec3 { 0, x, c };            
        } else if (hsv.r >= 240 && hsv.r < 300) {
            cleanRgb = glm::vec3 { x, 0, c };            
        } else if (hsv.r >= 300 && hsv.r < 360) {
            cleanRgb = glm::vec3 { c, 0, x };                        
        } 
#ifdef VISION_IS_DEBUG
        else {
            VISION_ASSERT(false, "unknown case {}", hsv.r);
        }
#endif

        return { cleanRgb.r + m, cleanRgb.g + m, cleanRgb.b + m};
    }

    static glm::vec3 convert_rgb_to_hsv(glm::vec3 rgb) {
        // clamp rgb vector to rgb range
        rgb = glm::clamp(rgb, glm::vec3 { 0 }, glm::vec3 { 255 });

        // first we are creating a normalized color 
        auto normalizedColor = glm::vec3 {  
            static_cast<float>(rgb.x) / 255.0f, 
            static_cast<float>(rgb.y) / 255.0f, 
            static_cast<float>(rgb.z) / 255.0f, 
        };

        // find maximum and minimum of normalized color
        // note: also we are using here a std version of min/max because we can pass initializer list to it
        auto colorMax = std::max({ normalizedColor.r, normalizedColor.g, normalizedColor.b });
        auto colorMin = std::min({ normalizedColor.r, normalizedColor.g, normalizedColor.b });
        auto colorDelta = colorMax - colorMin;            
        auto hsvColor = glm::vec3 { 0 };

        // calculate a hue 
        if (colorDelta == 0) {
            hsvColor.r = 0;
        } else if (colorMax == normalizedColor.r) {
            hsvColor.r = glm::mod((normalizedColor.g - normalizedColor.b) / colorDelta, 6.0f);
        } else if (colorMax == normalizedColor.g) {
            hsvColor.r = ((normalizedColor.b - normalizedColor.r) / colorDelta) + 2;
        } else if (colorMax == normalizedColor.b) {                
            hsvColor.r = ((normalizedColor.r - normalizedColor.g) / colorDelta) + 4;
        }
        hsvColor.r = 60.0f * hsvColor.r;

        // for avoiding small float errors, or not sdd          
        if (hsvColor.r >= 360.0f) {
            hsvColor.r = 0.0f;
        }

#ifdef VISION_IS_DEBUG  
        VISION_ASSERT((hsvColor.r >= 0 && hsvColor.r < 360), "hue out of range ({})", hsvColor.r);
#endif
        // now calculate saturation
        if (colorMax == 0) {
            hsvColor.g = 0;
        } else {
            hsvColor.g = (colorDelta / colorMax);
        }

#ifdef VISION_IS_DEBUG  
        VISION_ASSERT((hsvColor.g >= 0 && hsvColor.g <= 1), "saturation out of range ({})", hsvColor.g);
#endif
        // and last set value
        hsvColor.b = colorMax;

#ifdef VISION_IS_DEBUG  
        VISION_ASSERT((hsvColor.b >= 0 && hsvColor.b <= 1), "value out of range ({})", hsvColor.b);
#endif
        return hsvColor;
    }
}
