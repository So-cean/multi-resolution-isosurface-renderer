#include "isoviz/cpu_renderer.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <stdexcept>
#include <vector>

int main() try {
    isoviz::CpuRenderSettings settings;
    settings.width = 40;
    settings.height = 32;
    settings.samples_per_pixel = 1;
    settings.refinement_steps = 5;
    isoviz::CpuRenderStats stats;
    const auto image = isoviz::render_reference_cpu(settings, &stats);
    if (image.pixels.size() != 40U * 32U * 3U) throw std::runtime_error("unexpected CPU image size");
    if (stats.primary_rays != 40U * 32U || stats.volume_samples == 0 ||
        stats.refined_level_samples == 0 || stats.kd_queries == 0) {
        throw std::runtime_error("CPU renderer did not exercise the expected traversal path");
    }
    const auto [minimum, maximum] = std::minmax_element(image.pixels.begin(), image.pixels.end());
    if (*maximum - *minimum < 32) throw std::runtime_error("CPU reference image has insufficient contrast");

    const auto output = std::filesystem::temp_directory_path() / "isoviz-cpu-renderer-test.png";
    isoviz::write_png(output, image);
    std::vector<unsigned char> actual(8);
    {
        std::ifstream input(output, std::ios::binary);
        input.read(reinterpret_cast<char*>(actual.data()), static_cast<std::streamsize>(actual.size()));
    }
    std::filesystem::remove(output);
    if (actual != std::vector<unsigned char>({137, 80, 78, 71, 13, 10, 26, 10})) {
        throw std::runtime_error("CPU renderer did not write a PNG file");
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
