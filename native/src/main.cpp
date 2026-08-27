#include <algorithm>
#include <cmath>
#include <iostream>

#include "isoviz/gpu_backends.hpp"
#include "isoviz/render_settings.hpp"
#include "isoviz/volume.hpp"

int main() {
    const isoviz::RenderSettings settings{};

    std::cout << "IsoViz native scaffold\n"
              << "resolution: " << settings.width << 'x' << settings.height << '\n'
              << "CUDA backend: " << (ISOVIZ_ENABLE_CUDA ? "enabled" : "disabled") << '\n'
              << "Vulkan backend: " << (ISOVIZ_ENABLE_VULKAN ? "enabled" : "disabled") << '\n';

    const auto reference = isoviz::make_reference_volume(32);
    std::cout << "reference volume: " << reference.voxel_count() << " voxels\n";

#if ISOVIZ_ENABLE_CUDA
    const auto cuda_values = isoviz::generate_reference_volume_cuda(32);
    float max_error = 0.0F;
    for (std::size_t i = 0; i < cuda_values.size(); ++i) {
        max_error = std::max(max_error, std::abs(cuda_values[i] - reference.values[i]));
    }
    std::cout << "CUDA/CPU max error: " << max_error << '\n';
    if (max_error > 2.0e-5F) return 2;
#endif

#if ISOVIZ_ENABLE_VULKAN
    std::cout << "Vulkan device: " << isoviz::vulkan_device_name() << '\n';
#endif
    return 0;
}
