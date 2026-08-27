#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#include "isoviz/volume.hpp"

int main() {
    const auto require = [](const bool condition, const char* message) {
        if (!condition) throw std::runtime_error(message);
    };
    const auto volume = isoviz::make_reference_volume(17);
    require(volume.voxel_count() == 17U * 17U * 17U, "unexpected voxel count");
    require(volume.sample(0.5F, 0.5F, 0.5F) > 0.5F, "center signal is too weak");
    require(volume.sample(0.0F, 0.0F, 0.0F) < 0.05F, "corner should be empty");

    const auto path = std::filesystem::temp_directory_path() / "isoviz-volume-test.ivol";
    isoviz::write_ivol(path, volume);
    const auto restored = isoviz::read_ivol(path);
    std::filesystem::remove(path);

    require(restored.width == volume.width, "width changed after IVOL round trip");
    require(restored.height == volume.height, "height changed after IVOL round trip");
    require(restored.depth == volume.depth, "depth changed after IVOL round trip");
    require(restored.values == volume.values, "payload changed after IVOL round trip");
    require(std::abs(restored.sample(0.35F, 0.6F, 0.4F) - volume.sample(0.35F, 0.6F, 0.4F)) < 1.0e-6F,
            "trilinear sampling changed after IVOL round trip");
    std::cout << "isoviz core tests passed\n";
}
