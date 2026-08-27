#pragma once

#include <cstdint>
#include <vector>

namespace isoviz {

[[nodiscard]] std::vector<float> generate_reference_volume_cuda(std::uint32_t size);

}  // namespace isoviz
