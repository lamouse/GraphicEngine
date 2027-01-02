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
        ~Device();
        /// Returns the main graphics queue.
        [[nodiscard]] auto getGraphicsQueue() const -> vk::Queue { return m_graphics_queue; }
        [[nodiscard]] auto logical() const -> const LogicDevice& { return m_logical; }
        [[nodiscard]] auto getPhysical() const -> vk::PhysicalDevice { return m_physical; }
        [[nodiscard]] auto getAllocator() const -> VmaAllocator { return m_allocator; }
        [[nodiscard]] auto hasDebuggingToolAttached() const -> bool {
            for (const vk::PhysicalDeviceToolProperties& tool : m_physical.getToolProperties()) {
                if (tool.purposes & vk::ToolPurposeFlagBits::eDebugMarkersEXT) {
                    return true;
                }
            }
            return false;
        }
        /// Returns the VMA allocator.
        /// Returns the main present queue.
        [[nodiscard]] auto getPresentQueue() const -> vk::Queue { return m_present_queue; }
        /// Returns the main compute queue.
        [[nodiscard]] auto getComputeQueue() const -> vk::Queue { return m_compute_queue; }

        /// Returns main graphics queue family index.
        [[nodiscard]] auto getGraphicsFamily() const -> uint32_t { return m_graphics_family; }

        /// Returns main present queue family index.
        [[nodiscard]] auto getPresentFamily() const -> uint32_t { return m_present_family; }

        /// Returns main compute queue family index.
        [[nodiscard]] auto getComputeFamily() const -> uint32_t { return m_compute_family; }
        [[nodiscard]] auto getInstanceVersion() const -> uint32_t { return m_instance_version; }
        /// Returns true if VK_KHR_swapchain_mutable_format is enabled.
        [[nodiscard]] auto isKhrSwapchainMutableFormatEnabled() const -> bool {
            return m_extensions.swapchain_mutable_format;
        }

        /// Returns true if the nullDescriptor feature was enabled.
        [[nodiscard]] auto hasNullDescriptor() const -> bool {
            return m_features.robustness2.nullDescriptor != 0;
        }
        /// Returns true if the timelineSemaphore feature was enabled.
        [[nodiscard]] auto hasTimelineSemaphore() const -> bool {
            return m_features.vulkan12.timelineSemaphore != 0;
        }

    private:
        /// Required extensions: a device missing any listed extension is rejected.
        static constexpr auto REQUIRED_EXTENSIONS = std::array{
            vk::EXTConservativeRasterizationExtensionName,
            vk::EXTToolingInfoExtensionName,
            vk::KHRPushDescriptorExtensionName,
            vk::KHRSwapchainExtensionName,
            vk::KHRSwapchainMutableFormatExtensionName,
        };
        /// Optional extensions: enabled when available; feature structs with matching names
        /// automatically enable all feature flags the device supports.
        static constexpr auto RECOMMENDED_EXTENSIONS = std::array{
            vk::EXTConservativeRasterizationExtensionName,
            vk::EXTExtendedDynamicStateExtensionName,
            vk::EXTExtendedDynamicState2ExtensionName,
            vk::EXTExtendedDynamicState3ExtensionName,
            vk::EXTLineRasterizationExtensionName,
            vk::EXTVertexInputDynamicStateExtensionName,
        };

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
        DeviceExtensions m_extensions{};

        /// Required feature flags: a requested flag unsupported by the device rejects it.
        /// Extension names are derived from the corresponding PhysicalDevice*Features struct.
        DeviceFeatures m_features{
            .vulkan12 = {.timelineSemaphore = vk::True},
            .vulkan13 = {.dynamicRendering = vk::True},

        };
        /// Optional feature flags: enabled only when their core version or providing extension and
        /// the feature itself are supported. Add feature2 structs here to opt into their flags.
        DeviceFeatures m_optional_features{
            .robustness2 = {.nullDescriptor = vk::True},
        };
};
}  // namespace render::vulkan
