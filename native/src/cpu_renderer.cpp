#include "isoviz/cpu_renderer.hpp"

#include "isoviz/volume.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <limits>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace isoviz {
namespace {

struct Vec3 {
    float x{};
    float y{};
    float z{};

    float& operator[](const int axis) { return axis == 0 ? x : axis == 1 ? y : z; }
    float operator[](const int axis) const { return axis == 0 ? x : axis == 1 ? y : z; }
};

Vec3 operator+(const Vec3 a, const Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(const Vec3 a, const Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator-(const Vec3 v) { return {-v.x, -v.y, -v.z}; }
Vec3 operator*(const Vec3 v, const float s) { return {v.x * s, v.y * s, v.z * s}; }
Vec3 operator*(const float s, const Vec3 v) { return v * s; }
Vec3 operator*(const Vec3 a, const Vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
Vec3 operator/(const Vec3 v, const float s) { return v * (1.0F / s); }

float dot(const Vec3 a, const Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(const Vec3 a, const Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
float length(const Vec3 v) { return std::sqrt(dot(v, v)); }
Vec3 normalize(const Vec3 v) {
    const auto magnitude = length(v);
    return magnitude > 1.0e-12F ? v / magnitude : Vec3{};
}
Vec3 mix(const Vec3 a, const Vec3 b, const float t) { return a * (1.0F - t) + b * t; }

struct Ray {
    Vec3 origin;
    Vec3 direction;
    Vec3 at(const float t) const { return origin + direction * t; }
};

struct Bounds {
    Vec3 minimum;
    Vec3 maximum;

    bool contains(const Vec3 p) const {
        return p.x >= minimum.x && p.y >= minimum.y && p.z >= minimum.z &&
               p.x <= maximum.x && p.y <= maximum.y && p.z <= maximum.z;
    }
    int longest_axis() const {
        const auto extent = maximum - minimum;
        return extent.x >= extent.y && extent.x >= extent.z ? 0 : extent.y >= extent.z ? 1 : 2;
    }
};

bool intersect_bounds(const Ray& ray, const Bounds& bounds, float& near_t, float& far_t) {
    near_t = 0.0F;
    far_t = std::numeric_limits<float>::infinity();
    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(ray.direction[axis]) < 1.0e-9F) {
            if (ray.origin[axis] < bounds.minimum[axis] || ray.origin[axis] > bounds.maximum[axis]) return false;
            continue;
        }
        auto a = (bounds.minimum[axis] - ray.origin[axis]) / ray.direction[axis];
        auto b = (bounds.maximum[axis] - ray.origin[axis]) / ray.direction[axis];
        if (a > b) std::swap(a, b);
        near_t = std::max(near_t, a);
        far_t = std::min(far_t, b);
        if (near_t > far_t) return false;
    }
    return true;
}

struct VolumeRegion {
    Volume volume;
    Bounds bounds;
    float spacing{};
};

Volume make_region_volume(const std::uint32_t size, const Bounds& bounds) {
    Volume volume{size, size, size, std::vector<float>(static_cast<std::size_t>(size) * size * size)};
    for (std::uint32_t z = 0; z < size; ++z) {
        for (std::uint32_t y = 0; y < size; ++y) {
            for (std::uint32_t x = 0; x < size; ++x) {
                const Vec3 unit{static_cast<float>(x) / static_cast<float>(size - 1),
                                static_cast<float>(y) / static_cast<float>(size - 1),
                                static_cast<float>(z) / static_cast<float>(size - 1)};
                const auto world = bounds.minimum + (bounds.maximum - bounds.minimum) * unit;
                volume.values[(static_cast<std::size_t>(z) * size + y) * size + x] =
                    reference_field(world.x, world.y, world.z);
            }
        }
    }
    return volume;
}

class BitmapKdTree {
public:
    explicit BitmapKdTree(const std::vector<VolumeRegion>& regions) : regions_(regions) {
        if (regions.empty() || regions.size() > 32) throw std::invalid_argument("KD-tree supports 1 to 32 regions");
        whole_ = regions.front().bounds;
        for (const auto& region : regions) {
            whole_.minimum.x = std::min(whole_.minimum.x, region.bounds.minimum.x);
            whole_.minimum.y = std::min(whole_.minimum.y, region.bounds.minimum.y);
            whole_.minimum.z = std::min(whole_.minimum.z, region.bounds.minimum.z);
            whole_.maximum.x = std::max(whole_.maximum.x, region.bounds.maximum.x);
            whole_.maximum.y = std::max(whole_.maximum.y, region.bounds.maximum.y);
            whole_.maximum.z = std::max(whole_.maximum.z, region.bounds.maximum.z);
        }
        const auto mask = regions.size() == 32 ? std::numeric_limits<std::uint32_t>::max()
                                               : (std::uint32_t{1} << regions.size()) - 1;
        root_ = build(mask, whole_, 0);
    }

    std::uint32_t query(const Vec3 point) const {
        auto* node = root_.get();
        while (node->left && node->right) {
            node = point[node->axis] < node->split ? node->left.get() : node->right.get();
        }
        return node->mask;
    }

    const Bounds& bounds() const { return whole_; }

private:
    struct Node {
        std::uint32_t mask{};
        int axis{};
        float split{};
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    std::uint32_t overlapping_mask(const std::uint32_t mask, const Bounds& bounds) const {
        std::uint32_t result = 0;
        for (std::uint32_t index = 0; index < regions_.size(); ++index) {
            if ((mask & (std::uint32_t{1} << index)) == 0) continue;
            const auto& r = regions_[index].bounds;
            const bool overlap = r.minimum.x <= bounds.maximum.x && r.maximum.x >= bounds.minimum.x &&
                                 r.minimum.y <= bounds.maximum.y && r.maximum.y >= bounds.minimum.y &&
                                 r.minimum.z <= bounds.maximum.z && r.maximum.z >= bounds.minimum.z;
            if (overlap) result |= std::uint32_t{1} << index;
        }
        return result;
    }

    std::unique_ptr<Node> build(const std::uint32_t mask, const Bounds& bounds, const int depth) const {
        auto node = std::make_unique<Node>();
        node->mask = mask;
        if (std::popcount(mask) <= 1 || depth >= 16) return node;
        const int axis = bounds.longest_axis();
        std::vector<float> candidates;
        for (std::uint32_t index = 0; index < regions_.size(); ++index) {
            if ((mask & (std::uint32_t{1} << index)) == 0) continue;
            const auto& region = regions_[index].bounds;
            if (region.minimum[axis] > bounds.minimum[axis] + 1.0e-6F &&
                region.minimum[axis] < bounds.maximum[axis] - 1.0e-6F) candidates.push_back(region.minimum[axis]);
            if (region.maximum[axis] > bounds.minimum[axis] + 1.0e-6F &&
                region.maximum[axis] < bounds.maximum[axis] - 1.0e-6F) candidates.push_back(region.maximum[axis]);
        }
        if (candidates.empty()) return node;
        std::sort(candidates.begin(), candidates.end());
        const float split = candidates[candidates.size() / 2];
        auto left_bounds = bounds;
        auto right_bounds = bounds;
        left_bounds.maximum[axis] = split;
        right_bounds.minimum[axis] = split;
        const auto left_mask = overlapping_mask(mask, left_bounds);
        const auto right_mask = overlapping_mask(mask, right_bounds);
        if (left_mask == 0 || right_mask == 0 || (left_mask == mask && right_mask == mask)) return node;
        node->axis = axis;
        node->split = split;
        node->left = build(left_mask, left_bounds, depth + 1);
        node->right = build(right_mask, right_bounds, depth + 1);
        return node;
    }

    const std::vector<VolumeRegion>& regions_;
    Bounds whole_{};
    std::unique_ptr<Node> root_;
};

struct TraceCounters {
    std::uint64_t samples{};
    std::uint64_t refined_samples{};
    std::uint64_t kd_queries{};
};

class MultiResolutionField {
public:
    explicit MultiResolutionField(std::vector<VolumeRegion> regions)
        : regions_(std::move(regions)), tree_(regions_) {}

    float sample(const Vec3 point, float* spacing, TraceCounters& counters) const {
        ++counters.kd_queries;
        const auto mask = tree_.query(point);
        const VolumeRegion* selected = nullptr;
        for (std::uint32_t index = 0; index < regions_.size(); ++index) {
            if ((mask & (std::uint32_t{1} << index)) == 0 || !regions_[index].bounds.contains(point)) continue;
            if (!selected || regions_[index].spacing < selected->spacing) selected = &regions_[index];
        }
        if (!selected) return 0.0F;
        const auto extent = selected->bounds.maximum - selected->bounds.minimum;
        const auto local = point - selected->bounds.minimum;
        ++counters.samples;
        if (selected != regions_.data()) ++counters.refined_samples;
        if (spacing) *spacing = selected->spacing;
        return selected->volume.sample(local.x / extent.x, local.y / extent.y, local.z / extent.z);
    }

    const Bounds& bounds() const { return tree_.bounds(); }

private:
    std::vector<VolumeRegion> regions_;
    BitmapKdTree tree_;
};

MultiResolutionField make_reference_field() {
    const Bounds whole{{-1.0F, -1.0F, -1.0F}, {1.0F, 1.0F, 1.0F}};
    const Bounds refinement{{-0.78F, -0.72F, -0.72F}, {0.48F, 0.72F, 0.72F}};
    std::vector<VolumeRegion> regions;
    regions.push_back({make_region_volume(49, whole), whole, 2.0F / 48.0F});
    regions.push_back({make_region_volume(81, refinement), refinement, 1.44F / 80.0F});
    return MultiResolutionField(std::move(regions));
}

std::uint32_t hash(std::uint32_t value) {
    value ^= value >> 16;
    value *= 0x7feb352dU;
    value ^= value >> 15;
    value *= 0x846ca68bU;
    return value ^ (value >> 16);
}

float random01(std::uint32_t seed) { return static_cast<float>(hash(seed) & 0x00ffffffU) / 16777216.0F; }

Vec3 gradient(const MultiResolutionField& field, const Vec3 p, const float spacing, TraceCounters& counters) {
    const auto e = std::max(spacing * 0.55F, 0.002F);
    const auto dx = field.sample(p + Vec3{e, 0, 0}, nullptr, counters) -
                    field.sample(p - Vec3{e, 0, 0}, nullptr, counters);
    const auto dy = field.sample(p + Vec3{0, e, 0}, nullptr, counters) -
                    field.sample(p - Vec3{0, e, 0}, nullptr, counters);
    const auto dz = field.sample(p + Vec3{0, 0, e}, nullptr, counters) -
                    field.sample(p - Vec3{0, 0, e}, nullptr, counters);
    return normalize(Vec3{dx, dy, dz});
}

Vec3 background(const Ray& ray) {
    const auto t = std::clamp(ray.direction.y * 0.5F + 0.5F, 0.0F, 1.0F);
    return mix({0.008F, 0.014F, 0.025F}, {0.025F, 0.075F, 0.095F}, t);
}

Vec3 shade(const MultiResolutionField& field, const Ray& ray, const Vec3 hit, const float spacing,
           TraceCounters& counters) {
    auto normal = -gradient(field, hit, spacing, counters);
    if (dot(normal, ray.direction) > 0.0F) normal = -normal;
    const auto light = normalize(Vec3{-0.55F, 0.8F, 0.65F});
    const auto view = -ray.direction;
    const auto half_vector = normalize(light + view);
    const auto diffuse = std::max(dot(normal, light), 0.0F);
    const auto specular = std::pow(std::max(dot(normal, half_vector), 0.0F), 42.0F);
    const auto rim = std::pow(1.0F - std::max(dot(normal, view), 0.0F), 2.2F);
    const auto band = std::clamp(0.5F + 0.38F * hit.x - 0.16F * hit.z +
                                 0.12F * std::sin(7.0F * hit.y), 0.0F, 1.0F);
    const auto base = mix({0.035F, 0.28F, 0.95F}, {0.98F, 0.22F, 0.08F}, band);
    return base * (0.16F + 0.84F * diffuse) + Vec3{1.0F, 0.86F, 0.62F} * specular * 0.75F +
           Vec3{0.12F, 0.75F, 0.9F} * rim * 0.32F;
}

Vec3 trace(const MultiResolutionField& field, const Ray& ray, const CpuRenderSettings& settings,
           TraceCounters& counters) {
    float near_t{};
    float far_t{};
    if (!intersect_bounds(ray, field.bounds(), near_t, far_t)) return background(ray);
    auto t = near_t + 1.0e-4F;
    float spacing{};
    auto previous = field.sample(ray.at(t), &spacing, counters);
    while (t < far_t) {
        const auto step = std::max(spacing * settings.step_scale, 0.0025F);
        const auto next_t = std::min(t + step, far_t);
        float next_spacing{};
        const auto current = field.sample(ray.at(next_t), &next_spacing, counters);
        if ((previous - settings.iso_value) * (current - settings.iso_value) <= 0.0F &&
            std::abs(current - previous) > 1.0e-7F) {
            auto low = t;
            auto high = next_t;
            auto low_value = previous;
            for (std::uint32_t iteration = 0; iteration < settings.refinement_steps; ++iteration) {
                const auto middle = 0.5F * (low + high);
                const auto middle_value = field.sample(ray.at(middle), nullptr, counters);
                if ((low_value - settings.iso_value) * (middle_value - settings.iso_value) <= 0.0F) {
                    high = middle;
                } else {
                    low = middle;
                    low_value = middle_value;
                }
            }
            const auto hit_t = 0.5F * (low + high);
            return shade(field, ray, ray.at(hit_t), std::min(spacing, next_spacing), counters);
        }
        t = next_t;
        previous = current;
        spacing = next_spacing;
    }
    return background(ray);
}

std::uint8_t linear_to_srgb8(const float value) {
    const auto clamped = std::clamp(value, 0.0F, 1.0F);
    const auto srgb = clamped <= 0.0031308F ? 12.92F * clamped
                                            : 1.055F * std::pow(clamped, 1.0F / 2.4F) - 0.055F;
    return static_cast<std::uint8_t>(std::lround(std::clamp(srgb, 0.0F, 1.0F) * 255.0F));
}

std::uint32_t crc32(const std::uint8_t* data, const std::size_t size) {
    std::uint32_t crc = 0xffffffffU;
    for (std::size_t index = 0; index < size; ++index) {
        crc ^= data[index];
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xedb88320U & (0U - (crc & 1U)));
    }
    return crc ^ 0xffffffffU;
}

void append_u32(std::vector<std::uint8_t>& output, const std::uint32_t value) {
    output.push_back(static_cast<std::uint8_t>(value >> 24));
    output.push_back(static_cast<std::uint8_t>(value >> 16));
    output.push_back(static_cast<std::uint8_t>(value >> 8));
    output.push_back(static_cast<std::uint8_t>(value));
}

void append_chunk(std::vector<std::uint8_t>& png, const std::array<char, 4>& type,
                  const std::vector<std::uint8_t>& payload) {
    append_u32(png, static_cast<std::uint32_t>(payload.size()));
    const auto crc_begin = png.size();
    for (const auto character : type) png.push_back(static_cast<std::uint8_t>(character));
    png.insert(png.end(), payload.begin(), payload.end());
    append_u32(png, crc32(png.data() + crc_begin, png.size() - crc_begin));
}

}  // namespace

Rgb8Image render_reference_cpu(const CpuRenderSettings& settings, CpuRenderStats* stats) {
    if (settings.width == 0 || settings.height == 0 || settings.samples_per_pixel == 0 ||
        settings.step_scale <= 0.0F) {
        throw std::invalid_argument("CPU render dimensions, samples, and step scale must be positive");
    }
    const auto field = make_reference_field();
    Rgb8Image image{settings.width, settings.height,
                    std::vector<std::uint8_t>(static_cast<std::size_t>(settings.width) * settings.height * 3)};
    std::vector<TraceCounters> counters(settings.width);
    const Vec3 camera_position{2.65F, 1.35F, 3.15F};
    const Vec3 target{-0.03F, 0.0F, 0.0F};
    const auto forward = normalize(target - camera_position);
    const auto right = normalize(cross(forward, {0, 1, 0}));
    const auto up = cross(right, forward);
    const auto half_height = std::tan(39.0F * 3.14159265358979323846F / 360.0F);
    const auto aspect = static_cast<float>(settings.width) / static_cast<float>(settings.height);

#if defined(_OPENMP)
#pragma omp parallel for schedule(dynamic)
#endif
    for (std::int64_t x = 0; x < static_cast<std::int64_t>(settings.width); ++x) {
        auto& local_counters = counters[static_cast<std::size_t>(x)];
        for (std::uint32_t y = 0; y < settings.height; ++y) {
            Vec3 radiance{};
            for (std::uint32_t sample = 0; sample < settings.samples_per_pixel; ++sample) {
                const auto seed = (static_cast<std::uint32_t>(x) * 73856093U) ^ (y * 19349663U) ^
                                  (sample * 83492791U);
                const auto jitter_x = settings.samples_per_pixel == 1 ? 0.5F : random01(seed);
                const auto jitter_y = settings.samples_per_pixel == 1 ? 0.5F : random01(seed ^ 0x9e3779b9U);
                const auto screen_x = (2.0F * (static_cast<float>(x) + jitter_x) /
                                       static_cast<float>(settings.width) - 1.0F) * aspect * half_height;
                const auto screen_y = (1.0F - 2.0F * (static_cast<float>(y) + jitter_y) /
                                       static_cast<float>(settings.height)) * half_height;
                const Ray ray{camera_position, normalize(forward + right * screen_x + up * screen_y)};
                radiance = radiance + trace(field, ray, settings, local_counters);
            }
            radiance = radiance / static_cast<float>(settings.samples_per_pixel);
            const auto offset = (static_cast<std::size_t>(y) * settings.width + static_cast<std::size_t>(x)) * 3;
            image.pixels[offset] = linear_to_srgb8(radiance.x);
            image.pixels[offset + 1] = linear_to_srgb8(radiance.y);
            image.pixels[offset + 2] = linear_to_srgb8(radiance.z);
        }
    }
    if (stats) {
        stats->primary_rays = static_cast<std::uint64_t>(settings.width) * settings.height * settings.samples_per_pixel;
        stats->volume_samples = std::accumulate(counters.begin(), counters.end(), std::uint64_t{},
                                                [](const auto total, const auto& c) { return total + c.samples; });
        stats->refined_level_samples = std::accumulate(
            counters.begin(), counters.end(), std::uint64_t{},
            [](const auto total, const auto& c) { return total + c.refined_samples; });
        stats->kd_queries = std::accumulate(counters.begin(), counters.end(), std::uint64_t{},
                                            [](const auto total, const auto& c) { return total + c.kd_queries; });
    }
    return image;
}

void write_png(const std::filesystem::path& path, const Rgb8Image& image) {
    if (image.width == 0 || image.height == 0 ||
        image.pixels.size() != static_cast<std::size_t>(image.width) * image.height * 3) {
        throw std::invalid_argument("PNG image storage does not match its dimensions");
    }
    std::vector<std::uint8_t> raw;
    raw.reserve(static_cast<std::size_t>(image.height) * (static_cast<std::size_t>(image.width) * 3 + 1));
    for (std::uint32_t y = 0; y < image.height; ++y) {
        raw.push_back(0);
        const auto begin = image.pixels.begin() + static_cast<std::ptrdiff_t>(y) * image.width * 3;
        raw.insert(raw.end(), begin, begin + static_cast<std::ptrdiff_t>(image.width) * 3);
    }

    std::vector<std::uint8_t> zlib{0x78, 0x01};
    for (std::size_t offset = 0; offset < raw.size();) {
        const auto block_size = std::min<std::size_t>(65535, raw.size() - offset);
        zlib.push_back(offset + block_size == raw.size() ? 1 : 0);
        zlib.push_back(static_cast<std::uint8_t>(block_size));
        zlib.push_back(static_cast<std::uint8_t>(block_size >> 8));
        const auto complement = static_cast<std::uint16_t>(~static_cast<std::uint16_t>(block_size));
        zlib.push_back(static_cast<std::uint8_t>(complement));
        zlib.push_back(static_cast<std::uint8_t>(complement >> 8));
        zlib.insert(zlib.end(), raw.begin() + static_cast<std::ptrdiff_t>(offset),
                    raw.begin() + static_cast<std::ptrdiff_t>(offset + block_size));
        offset += block_size;
    }
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    for (const auto byte : raw) {
        a = (a + byte) % 65521U;
        b = (b + a) % 65521U;
    }
    append_u32(zlib, (b << 16) | a);

    std::vector<std::uint8_t> png{137, 80, 78, 71, 13, 10, 26, 10};
    std::vector<std::uint8_t> header;
    append_u32(header, image.width);
    append_u32(header, image.height);
    header.insert(header.end(), {8, 2, 0, 0, 0});
    append_chunk(png, {'I', 'H', 'D', 'R'}, header);
    append_chunk(png, {'I', 'D', 'A', 'T'}, zlib);
    append_chunk(png, {'I', 'E', 'N', 'D'}, {});

    if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path());
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) throw std::runtime_error("could not open PNG output");
    output.write(reinterpret_cast<const char*>(png.data()), static_cast<std::streamsize>(png.size()));
    if (!output) throw std::runtime_error("failed while writing PNG output");
}

}  // namespace isoviz
