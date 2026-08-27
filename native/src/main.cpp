#include <iostream>

#include "isoviz/render_settings.hpp"

int main() {
    const isoviz::RenderSettings settings{};

    std::cout << "IsoViz native scaffold\n"
              << "resolution: " << settings.width << 'x' << settings.height << '\n'
              << "CUDA backend: " << (ISOVIZ_ENABLE_CUDA ? "enabled" : "disabled") << '\n'
              << "Vulkan backend: " << (ISOVIZ_ENABLE_VULKAN ? "enabled" : "disabled") << '\n';
    return 0;
}

