#include <algorithm>
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>

#include "isoviz/volume.hpp"

namespace {

[[nodiscard]] std::uint32_t parse_size(const std::string_view text) {
    std::uint32_t size = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), size);
    if (error != std::errc{} || end != text.data() + text.size() || size < 2 || size > 1024) {
        throw std::invalid_argument("volume size must be an integer from 2 through 1024");
    }
    return size;
}

void print_summary(const isoviz::Volume& volume) {
    const auto [minimum, maximum] = std::minmax_element(volume.values.begin(), volume.values.end());
    std::cout << volume.width << 'x' << volume.height << 'x' << volume.depth
              << " voxels=" << volume.voxel_count()
              << " range=[" << *minimum << ", " << *maximum << "]\n";
}

void print_usage() {
    std::cerr << "Usage:\n"
              << "  isoviz_volume_tool generate <output.ivol> [size]\n"
              << "  isoviz_volume_tool inspect <input.ivol>\n";
}

}  // namespace

int main(const int argc, char** argv) {
    try {
        if (argc < 3) {
            print_usage();
            return 2;
        }

        const std::string_view command = argv[1];
        const std::filesystem::path path = argv[2];
        if (command == "generate") {
            const std::uint32_t size = argc >= 4 ? parse_size(argv[3]) : 64;
            if (const auto parent = path.parent_path(); !parent.empty()) {
                std::filesystem::create_directories(parent);
            }
            const auto volume = isoviz::make_reference_volume(size);
            isoviz::write_ivol(path, volume);
            std::cout << "wrote " << path.string() << ' ';
            print_summary(volume);
            return 0;
        }
        if (command == "inspect") {
            print_summary(isoviz::read_ivol(path));
            return 0;
        }

        print_usage();
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "isoviz_volume_tool: " << error.what() << '\n';
        return 1;
    }
}
