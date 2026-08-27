#pragma once

#include <cstdint>

namespace isoviz {

struct RenderSettings {
    std::uint32_t width = 1280;
    std::uint32_t height = 720;
    float iso_value = 0.05F;
    float step_scale = 0.5F;
    std::uint32_t samples_per_pixel = 1;
};

}  // namespace isoviz

