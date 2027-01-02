module;
#include "common/log.hpp"
#include "vma.hpp"
import std;

module render.vulkan.common;
import vulkan;
import :vulkan_wrapper;
import :features;
import :device;
namespace {
constexpr auto LOG_TAG = common::logger::Module::RenderVulkan;

/// True for the extensions which are only needed when the device presents to a swapchain.
[[nodiscard]] auto isSwapchainExtension(const char* extension) -> bool {
    return std::strcmp(extension, vk::KHRSwapchainExtensionName) == 0 ||
           std::strcmp(extension, vk::KHRSwapchainMutableFormatExtensionName) == 0;
}
}  // namespace
namespace render::vulkan {
Device::Device(vk::Instance instance, vk::PhysicalDevice physical, vk::SurfaceKHR surface)
    : m_instance(instance), m_physical(physical) {
    if (!getSuitability(surface != nullptr)) {
        LOG_ERROR(LOG_TAG, "Physical device is not suitable for rendering");
        throw std::runtime_error("Physical device is not suitable for rendering");
    }
    setupFamilies(surface);
    const auto queue_cis = getDeviceQueueCreateInfos();

    std::vector<const char*> extensions;
    extensions.reserve(m_loaded_extensions.size());
    for (const std::string& extension : m_loaded_extensions) {
        extensions.push_back(extension.c_str());
    }
    // Links the enabled feature structs of m_features behind the root of the pNext chain.
    const vk::PhysicalDeviceFeatures2 features2 = chainFeatures(m_features);
    m_logical = LogicDevice::Create(m_physical, queue_cis, extensions, &features2);

    m_graphics_queue = (*m_logical).getQueue(m_graphics_family, 0);
    m_present_queue = (*m_logical).getQueue(m_present_family, 0);
    m_compute_queue = (*m_logical).getQueue(m_compute_family, 0);

    VmaVulkanFunctions functions{};
    functions.vkGetInstanceProcAddr =
        vk::detail::defaultDispatchLoaderDynamic.vkGetInstanceProcAddr;
    functions.vkGetDeviceProcAddr = vk::detail::defaultDispatchLoaderDynamic.vkGetDeviceProcAddr;
    const VmaAllocatorCreateInfo allocator_info = {
        .flags = VMA_ALLOCATOR_CREATE_EXTERNALLY_SYNCHRONIZED_BIT,
        .physicalDevice = physical,
        .device = *m_logical,
        .preferredLargeHeapBlockSize = 0,
        .pAllocationCallbacks = nullptr,
        .pDeviceMemoryCallbacks = nullptr,
        .pHeapSizeLimit = nullptr,
        .pVulkanFunctions = &functions,
        .instance = instance,
        .vulkanApiVersion = vk::ApiVersion11,
        .pTypeExternalMemoryHandleTypes = nullptr,
    };
    const vk::Result allocator_result =
        static_cast<vk::Result>(vmaCreateAllocator(&allocator_info, &m_allocator));
    if (allocator_result != vk::Result::eSuccess) {
        LOG_ERROR(LOG_TAG, "Failed to create the VMA allocator, result: {}",
                  static_cast<int>(allocator_result));
        throw VulkanException(allocator_result);
    }
}
Device::~Device() { vmaDestroyAllocator(m_allocator); }

auto Device::getSuitability(bool requires_swapchain) -> bool {
    // Assume we will be suitable
    bool suitable = true;

    // Get available extensions.
    const auto extension_properties = m_physical.enumerateDeviceExtensionProperties();

    // Get the set of supported extensions.
    m_supported_extensions.clear();
    for (const vk::ExtensionProperties& property : extension_properties) {
        m_supported_extensions.insert(property.extensionName);
    }
    // Generate list of extensions to load.
    m_loaded_extensions.clear();

    // The device has to implement the API version the enabled core features require.
    const vk::PhysicalDeviceProperties properties = m_physical.getProperties();
    const std::uint32_t required_version = requiredApiVersion(m_features);
    if (properties.apiVersion < required_version) {
        LOG_ERROR(LOG_TAG, "Device {} supports Vulkan {}.{}, but {}.{} is required",
                  properties.deviceName.data(), vk::apiVersionMajor(properties.apiVersion),
                  vk::apiVersionMinor(properties.apiVersion), vk::apiVersionMajor(required_version),
                  vk::apiVersionMinor(required_version));
        suitable = false;
    }

    // Required extensions have to be reported by the device.
    for (const char* extension : REQUIRED_EXTENSIONS) {
        if (!requires_swapchain && isSwapchainExtension(extension)) {
            continue;
        }
        if (!m_supported_extensions.contains(extension)) {
            LOG_ERROR(LOG_TAG, "Required device extension {} is not available", extension);
            suitable = false;
            continue;
        }
        m_loaded_extensions.emplace(extension);
    }

    // Recommended extensions are enabled when the device provides them.
    for (const char* extension : RECOMMENDED_EXTENSIONS) {
        if (m_supported_extensions.contains(extension)) {
            m_loaded_extensions.emplace(extension);
        }
    }

    // Feature flags set in m_features are the renderer's requirements. Extension names for the
    // requested feature structs are selected automatically from the available extensions.
    const DeviceFeatures supported = querySupportedFeatures(m_physical);
    enableOptionalFeatures(m_features, m_optional_features, supported, extension_properties,
                           properties.apiVersion);
    const FeatureExtensionSelection selection =
        enableExtensionFeatures(m_features, extension_properties);
    for (const std::string& name : selection.unavailable) {
        LOG_ERROR(LOG_TAG, "Device doesn't provide an extension for required feature {}", name);
        suitable = false;
    }
    for (const char* extension : selection.extensions) {
        m_loaded_extensions.emplace(extension);
    }
    enableSupportedExtensionFeatures(m_features, supported, m_loaded_extensions);
    for (const std::string& name : unsupportedFeatures(m_features, supported)) {
        LOG_ERROR(LOG_TAG, "Device doesn't support required feature {}", name);
        suitable = false;
    }
    m_extensions = makeDeviceExtensions(m_loaded_extensions);
    return suitable;
}

void Device::setupFamilies(vk::SurfaceKHR surface) {
    auto queue_family_properties = m_physical.getQueueFamilyProperties();
    std::optional<uint32_t> graphics;
    std::optional<uint32_t> present;
    std::optional<uint32_t> compute;
    for (uint32_t index = 0; auto& queue_family : queue_family_properties) {
        if (graphics && (present || !surface) && compute) {
            break;
        }
        if (queue_family.queueCount == 0) {
            continue;
        }

        if ((queue_family.queueFlags & ::vk::QueueFlagBits::eGraphics) &&
            (queue_family.queueFlags & ::vk::QueueFlagBits::eCompute)) {
            graphics = index;
            compute = index;
        }
        if (surface && m_physical.getSurfaceSupportKHR(index, surface)) {
            present = index;
        }
        index++;
    }
    if (!graphics) {
        LOG_ERROR(LOG_TAG, "render vulkan Device lacks a graphics queue");
        throw std::runtime_error("vulkan Device lacks a graphics queue");
    }
    if (!compute) {
        LOG_ERROR(LOG_TAG, "render vulkan Device lacks a compute queue");
        throw std::runtime_error("vulkan Device lacks a compute queue");
    }
    if (surface && !present) {
        LOG_ERROR(LOG_TAG, "render Device lacks a present queue");
        throw std::runtime_error("vulkan Device lacks a present queue");
    }
    if (graphics) {
        m_graphics_family = *graphics;
    }
    if (present) {
        m_present_family = *present;
    }
    if (compute) {
        m_compute_family = *compute;
    }
}

auto Device::getDeviceQueueCreateInfos() const -> std::vector<vk::DeviceQueueCreateInfo> {
    static constexpr float QUEUE_PRIORITY = 1.0f;

    const std::unordered_set unique_queue_families{m_graphics_family, m_present_family,
                                                   m_compute_family};
    std::vector<vk::DeviceQueueCreateInfo> queue_cis;
    queue_cis.reserve(unique_queue_families.size());

    for (const uint32_t queue_family : unique_queue_families) {
        queue_cis.emplace_back(vk::DeviceQueueCreateInfo{
            .flags = vk::DeviceQueueCreateFlags(),
            .queueFamilyIndex = queue_family,
            .queueCount = 1,
            .pQueuePriorities = &QUEUE_PRIORITY,
        });
    }

    return queue_cis;
}

}  // namespace render::vulkan
