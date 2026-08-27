#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace isoviz {

[[nodiscard]] std::vector<float> generate_reference_volume_cuda(std::uint32_t size);
[[nodiscard]] std::string vulkan_device_name();

}  // namespace isoviz
