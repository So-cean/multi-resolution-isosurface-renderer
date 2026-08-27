#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace isoviz {

struct Volume {
    std::uint32_t width{};
    std::uint32_t height{};
    std::uint32_t depth{};
    std::vector<float> values;

    [[nodiscard]] std::size_t voxel_count() const noexcept;
    [[nodiscard]] float at(std::uint32_t x, std::uint32_t y, std::uint32_t z) const;
    [[nodiscard]] float sample(float x, float y, float z) const;
};

[[nodiscard]] float reference_field(float x, float y, float z) noexcept;
[[nodiscard]] Volume make_reference_volume(std::uint32_t size);

void write_ivol(const std::filesystem::path& path, const Volume& volume);
[[nodiscard]] Volume read_ivol(const std::filesystem::path& path);

}  // namespace isoviz
