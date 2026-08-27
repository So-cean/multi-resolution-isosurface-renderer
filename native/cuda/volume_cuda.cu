#include "isoviz/gpu_backends.hpp"

#include <cuda_runtime.h>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace isoviz {
namespace {

void check_cuda(const cudaError_t result, const char* operation) {
    if (result != cudaSuccess) {
        throw std::runtime_error(std::string(operation) + ": " + cudaGetErrorString(result));
    }
}

__device__ float device_field(const float x, const float y, const float z) {
    const float d1 = (x + 0.25F) * (x + 0.25F) + y * y + z * z;
    const float d2 = (x - 0.28F) * (x - 0.28F) + 1.21F * y * y + z * z;
    const float envelope = expf(-2.0F * (x * x + y * y + z * z));
    const float waves = 0.12F * envelope * sinf(5.0F * x) * sinf(5.0F * y) * sinf(5.0F * z);
    return fminf(fmaxf((expf(-4.0F * d1) + 0.85F * expf(-5.0F * d2) + waves) / 1.4F, 0.0F), 1.0F);
}

__global__ void generate_volume(float* values, const std::uint32_t size) {
    const std::uint32_t x = blockIdx.x * blockDim.x + threadIdx.x;
    const std::uint32_t y = blockIdx.y * blockDim.y + threadIdx.y;
    const std::uint32_t z = blockIdx.z * blockDim.z + threadIdx.z;
    if (x >= size || y >= size || z >= size) return;
    const float px = 2.0F * static_cast<float>(x) / static_cast<float>(size - 1) - 1.0F;
    const float py = 2.0F * static_cast<float>(y) / static_cast<float>(size - 1) - 1.0F;
    const float pz = 2.0F * static_cast<float>(z) / static_cast<float>(size - 1) - 1.0F;
    values[(static_cast<std::size_t>(z) * size + y) * size + x] = device_field(px, py, pz);
}

}  // namespace

std::vector<float> generate_reference_volume_cuda(const std::uint32_t size) {
    if (size < 2) throw std::invalid_argument("CUDA volume size must be at least 2");
    const std::size_t count = static_cast<std::size_t>(size) * size * size;
    float* device_values = nullptr;
    check_cuda(cudaMalloc(&device_values, count * sizeof(float)), "cudaMalloc");
    try {
        const dim3 block(8, 8, 4);
        const dim3 grid((size + block.x - 1) / block.x,
                        (size + block.y - 1) / block.y,
                        (size + block.z - 1) / block.z);
        generate_volume<<<grid, block>>>(device_values, size);
        check_cuda(cudaGetLastError(), "generate_volume launch");
        std::vector<float> values(count);
        check_cuda(cudaMemcpy(values.data(), device_values, count * sizeof(float), cudaMemcpyDeviceToHost),
                   "cudaMemcpy");
        check_cuda(cudaFree(device_values), "cudaFree");
        return values;
    } catch (...) {
        cudaFree(device_values);
        throw;
    }
}

}  // namespace isoviz
