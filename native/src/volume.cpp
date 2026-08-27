#include "isoviz/volume.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace isoviz {
namespace {

constexpr std::array<char, 4> kMagic{'I', 'V', 'O', 'L'};
constexpr std::uint32_t kVersion = 1;
constexpr std::uint32_t kFloat32 = 1;

struct Header {
    std::array<char, 4> magic;
    std::uint32_t version;
    std::uint32_t width;
    std::uint32_t height;
    std::uint32_t depth;
    std::uint32_t scalar_type;
};

static_assert(sizeof(Header) == 24);

[[nodiscard]] std::size_t checked_voxel_count(
    const std::uint32_t width,
    const std::uint32_t height,
    const std::uint32_t depth) {
    if (width == 0 || height == 0 || depth == 0) {
        throw std::invalid_argument("volume dimensions must be non-zero");
    }
    constexpr auto max_count = std::numeric_limits<std::size_t>::max() / sizeof(float);
    std::size_t count = width;
    if (height > max_count / count) {
        throw std::overflow_error("volume is too large");
    }
    count *= height;
    if (depth > max_count / count) {
        throw std::overflow_error("volume is too large");
    }
    return count * depth;
}

}  // namespace

std::size_t Volume::voxel_count() const noexcept {
    return static_cast<std::size_t>(width) * height * depth;
}

float Volume::at(const std::uint32_t x, const std::uint32_t y, const std::uint32_t z) const {
    if (x >= width || y >= height || z >= depth) {
        throw std::out_of_range("voxel coordinate is outside the volume");
    }
    return values[(static_cast<std::size_t>(z) * height + y) * width + x];
}

float Volume::sample(const float x, const float y, const float z) const {
    if (width == 0 || height == 0 || depth == 0 || values.size() != voxel_count()) {
        throw std::runtime_error("volume storage does not match its dimensions");
    }

    const float px = std::clamp(x, 0.0F, 1.0F) * static_cast<float>(width - 1);
    const float py = std::clamp(y, 0.0F, 1.0F) * static_cast<float>(height - 1);
    const float pz = std::clamp(z, 0.0F, 1.0F) * static_cast<float>(depth - 1);
    const auto x0 = static_cast<std::uint32_t>(std::floor(px));
    const auto y0 = static_cast<std::uint32_t>(std::floor(py));
    const auto z0 = static_cast<std::uint32_t>(std::floor(pz));
    const auto x1 = std::min(x0 + 1, width - 1);
    const auto y1 = std::min(y0 + 1, height - 1);
    const auto z1 = std::min(z0 + 1, depth - 1);
    const float tx = px - static_cast<float>(x0);
    const float ty = py - static_cast<float>(y0);
    const float tz = pz - static_cast<float>(z0);

    const auto mix = [](const float a, const float b, const float t) { return a + (b - a) * t; };
    const float c00 = mix(at(x0, y0, z0), at(x1, y0, z0), tx);
    const float c10 = mix(at(x0, y1, z0), at(x1, y1, z0), tx);
    const float c01 = mix(at(x0, y0, z1), at(x1, y0, z1), tx);
    const float c11 = mix(at(x0, y1, z1), at(x1, y1, z1), tx);
    return mix(mix(c00, c10, ty), mix(c01, c11, ty), tz);
}

float reference_field(const float x, const float y, const float z) noexcept {
    const float d1 = (x + 0.25F) * (x + 0.25F) + y * y + z * z;
    const float d2 = (x - 0.28F) * (x - 0.28F) + 1.21F * y * y + z * z;
    const float envelope = std::exp(-2.0F * (x * x + y * y + z * z));
    const float waves = 0.12F * envelope * std::sin(5.0F * x) * std::sin(5.0F * y) * std::sin(5.0F * z);
    return std::clamp((std::exp(-4.0F * d1) + 0.85F * std::exp(-5.0F * d2) + waves) / 1.4F, 0.0F, 1.0F);
}

Volume make_reference_volume(const std::uint32_t size) {
    if (size < 2) throw std::invalid_argument("reference volume size must be at least 2");
    const auto count = checked_voxel_count(size, size, size);
    Volume volume{size, size, size, std::vector<float>(count)};
    for (std::uint32_t z = 0; z < size; ++z) {
        for (std::uint32_t y = 0; y < size; ++y) {
            for (std::uint32_t x = 0; x < size; ++x) {
                const float px = 2.0F * static_cast<float>(x) / static_cast<float>(size - 1) - 1.0F;
                const float py = 2.0F * static_cast<float>(y) / static_cast<float>(size - 1) - 1.0F;
                const float pz = 2.0F * static_cast<float>(z) / static_cast<float>(size - 1) - 1.0F;
                volume.values[(static_cast<std::size_t>(z) * size + y) * size + x] = reference_field(px, py, pz);
            }
        }
    }
    return volume;
}

void write_ivol(const std::filesystem::path& path, const Volume& volume) {
    if (volume.values.size() != checked_voxel_count(volume.width, volume.height, volume.depth)) {
        throw std::invalid_argument("volume storage does not match its dimensions");
    }
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) throw std::runtime_error("could not open IVOL output");
    const Header header{kMagic, kVersion, volume.width, volume.height, volume.depth, kFloat32};
    output.write(reinterpret_cast<const char*>(&header), sizeof(header));
    output.write(reinterpret_cast<const char*>(volume.values.data()),
                 static_cast<std::streamsize>(volume.values.size() * sizeof(float)));
    if (!output) throw std::runtime_error("failed while writing IVOL data");
}

Volume read_ivol(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("could not open IVOL input");
    Header header{};
    input.read(reinterpret_cast<char*>(&header), sizeof(header));
    if (!input || header.magic != kMagic || header.version != kVersion || header.scalar_type != kFloat32) {
        throw std::runtime_error("unsupported or corrupt IVOL header");
    }
    Volume volume{header.width, header.height, header.depth,
                  std::vector<float>(checked_voxel_count(header.width, header.height, header.depth))};
    input.read(reinterpret_cast<char*>(volume.values.data()),
               static_cast<std::streamsize>(volume.values.size() * sizeof(float)));
    if (!input) throw std::runtime_error("truncated IVOL payload");
    return volume;
}

}  // namespace isoviz
