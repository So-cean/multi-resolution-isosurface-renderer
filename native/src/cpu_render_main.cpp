#include "isoviz/cpu_renderer.hpp"

#include <charconv>
#include <chrono>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

std::uint32_t parse_size(const std::string_view text, const char* name) {
    std::uint32_t value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || value == 0) {
        throw std::invalid_argument(std::string("invalid ") + name + ": " + std::string(text));
    }
    return value;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc < 2 || argc > 5) {
            std::cerr << "usage: isoviz_cpu_render <output.png> [width] [height] [spp]\n";
            return 2;
        }
        isoviz::CpuRenderSettings settings;
        if (argc >= 3) settings.width = parse_size(argv[2], "width");
        if (argc >= 4) settings.height = parse_size(argv[3], "height");
        if (argc >= 5) settings.samples_per_pixel = parse_size(argv[4], "samples per pixel");

        isoviz::CpuRenderStats stats;
        const auto started = std::chrono::steady_clock::now();
        const auto image = isoviz::render_reference_cpu(settings, &stats);
        isoviz::write_png(argv[1], image);
        const auto seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        std::cout << "CPU reference rendered " << settings.width << 'x' << settings.height
                  << " at " << settings.samples_per_pixel << " spp to " << argv[1] << '\n'
                  << "rays: " << stats.primary_rays << ", samples: " << stats.volume_samples
                  << " (refined level: " << stats.refined_level_samples << ')'
                  << ", kd queries: " << stats.kd_queries << ", time: " << seconds << " s\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "CPU render failed: " << error.what() << '\n';
        return 1;
    }
}
