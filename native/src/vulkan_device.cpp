#include "isoviz/gpu_backends.hpp"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace isoviz {

std::string vulkan_device_name() {
    const VkApplicationInfo app_info{
        VK_STRUCTURE_TYPE_APPLICATION_INFO,
        nullptr,
        "IsoViz",
        VK_MAKE_API_VERSION(0, 0, 1, 0),
        "IsoViz",
        VK_MAKE_API_VERSION(0, 0, 1, 0),
        VK_API_VERSION_1_2,
    };
    const VkInstanceCreateInfo create_info{
        VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        nullptr,
        0,
        &app_info,
        0,
        nullptr,
        0,
        nullptr,
    };
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&create_info, nullptr, &instance) != VK_SUCCESS) {
        throw std::runtime_error("vkCreateInstance failed");
    }

    std::uint32_t count = 0;
    if (vkEnumeratePhysicalDevices(instance, &count, nullptr) != VK_SUCCESS || count == 0) {
        vkDestroyInstance(instance, nullptr);
        throw std::runtime_error("no Vulkan physical device found");
    }
    std::vector<VkPhysicalDevice> devices(count);
    if (vkEnumeratePhysicalDevices(instance, &count, devices.data()) != VK_SUCCESS) {
        vkDestroyInstance(instance, nullptr);
        throw std::runtime_error("could not enumerate Vulkan devices");
    }
    const auto selected = std::find_if(devices.begin(), devices.end(), [](const VkPhysicalDevice device) {
        VkPhysicalDeviceProperties candidate{};
        vkGetPhysicalDeviceProperties(device, &candidate);
        return candidate.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
    });
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(selected != devices.end() ? *selected : devices.front(), &properties);
    const std::string name = properties.deviceName;
    vkDestroyInstance(instance, nullptr);
    return name;
}

}  // namespace isoviz
