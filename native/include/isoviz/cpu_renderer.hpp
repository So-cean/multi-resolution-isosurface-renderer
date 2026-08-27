#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace isoviz {

struct Rgb8Image {
    std::uint32_t width{};
    std::uint32_t height{};
    std::vector<std::uint8_t> pixels;
};

struct CpuRenderSettings {
    std::uint32_t width{512};
    std::uint32_t height{512};
    std::uint32_t samples_per_pixel{2};
    float iso_value{0.28F};
    float step_scale{0.65F};
    std::uint32_t refinement_steps{8};
};

struct CpuRenderStats {
    std::uint64_t primary_rays{};
    std::uint64_t volume_samples{};
    std::uint64_t refined_level_samples{};
    std::uint64_t kd_queries{};
};

[[nodiscard]] Rgb8Image render_reference_cpu(const CpuRenderSettings& settings,
                                             CpuRenderStats* stats = nullptr);
void write_png(const std::filesystem::path& path, const Rgb8Image& image);

}  // namespace isoviz
