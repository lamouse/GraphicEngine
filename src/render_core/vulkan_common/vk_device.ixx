module;
#include <vulkan/vulkan_core.h>
export module render.vulkan.common:device;
import :vulkan_wrapper;
import :features;

import vulkan;

export namespace render::vulkan {
class Device {
    public:
        explicit Device(vk::Instance instance, vk::PhysicalDevice physical, vk::SurfaceKHR surface);

    private:
        auto getSuitability(bool requires_swapchain) -> bool;
        void setupFamilies(vk::SurfaceKHR surface);
        [[nodiscard]] auto getDeviceQueueCreateInfos() const
            -> std::vector<vk::DeviceQueueCreateInfo>;
        vk::Instance m_instance;
        vk::PhysicalDevice m_physical;
        LogicDevice m_logical;
        vk::Queue m_graphics_queue;
        vk::Queue m_present_queue;
        vk::Queue m_compute_queue;

        uint32_t m_graphics_family{};
        uint32_t m_present_family{};
        uint32_t m_compute_family{};
        uint32_t m_instance_version{};
        VmaAllocator m_allocator{};  ///< VMA allocator.

        std::set<std::string, std::less<>> m_supported_extensions;  ///< Reported Vulkan extensions.
        std::set<std::string, std::less<>> m_loaded_extensions;     ///< Extensions to enable.

        /// Features requested from the device. Versioned core features are mandatory, extension
        /// features are enabled when the device supports them, see getSuitability().
        DeviceFeatures m_features{
            .vulkan12 = {.timelineSemaphore = vk::True},
            .vulkan13 = {.dynamicRendering = vk::True},
        };
};
}  // namespace render::vulkan
