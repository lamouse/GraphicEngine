module;
#include "render_core/vulkan_common/vma.hpp"
module render.vulkan.common;
import common.utils;
import vulkan;
import std;
import :vulkan_wrapper;

namespace {
auto IsMicrosoftDozen(const char* device_name) -> bool {
    return std::strstr(device_name, "Microsoft") != nullptr;
}

template <typename Compare>
void SortPhysicalDevices(std::vector<vk::PhysicalDevice>& devices, Compare compare) {
    std::stable_sort(devices.begin(), devices.end(), [&compare](const auto& lhs, const auto& rhs) {
        const auto lhs_properties = lhs.getProperties();
        const auto rhs_properties = rhs.getProperties();
        return compare(lhs_properties, rhs_properties);
    });
}

void SortPhysicalDevicesPerVendor(std::vector<vk::PhysicalDevice>& devices,
                                  std::initializer_list<std::uint32_t> vendor_order) {
    SortPhysicalDevices(devices, [&vendor_order](const auto& lhs, const auto& rhs) {
        const auto priority = [&vendor_order](std::uint32_t vendor_id) {
            return std::distance(vendor_order.begin(),
                                 std::find(vendor_order.begin(), vendor_order.end(), vendor_id));
        };
        return priority(lhs.vendorID) < priority(rhs.vendorID);
    });
}

void SortPhysicalDevices(std::vector<vk::PhysicalDevice>& devices) {
    // Sort by name, this will set a base and make GPUs with higher numbers appear first
    // (e.g. GTX 1650 will intentionally be listed before a GTX 1080).
    SortPhysicalDevices(devices, [](const auto& lhs, const auto& rhs) {
        return std::string_view{lhs.deviceName} > std::string_view{rhs.deviceName};
    });
    // Prefer discrete over non-discrete
    SortPhysicalDevices(devices, [](const auto& lhs, const auto& rhs) {
        return lhs.deviceType == vk::PhysicalDeviceType::eDiscreteGpu &&
               rhs.deviceType != vk::PhysicalDeviceType::eDiscreteGpu;
    });
    // Prefer Nvidia over AMD, AMD over Intel, Intel over the rest.
    SortPhysicalDevicesPerVendor(devices, {0x10DE, 0x1002, 0x8086});
    // Demote Microsoft's Dozen devices to the bottom.
    SortPhysicalDevices(devices, [](const auto& lhs, const auto& rhs) {
        return IsMicrosoftDozen(rhs.deviceName) && !IsMicrosoftDozen(lhs.deviceName);
    });
}

template <typename T>
void SetObjectName(vk::Device device, T handle, vk::ObjectType type, const char* name) {
    vk::DebugUtilsObjectNameInfoEXT nameInfoExt =
        vk::DebugUtilsObjectNameInfoEXT()
            .setObjectType(type)
            .setObjectHandle(reinterpret_cast<u64>(handle))
            .setPObjectName(name);

    device.setDebugUtilsObjectNameEXT(nameInfoExt);
}

}  // namespace

namespace render::vulkan {
auto VulkanException::what() const noexcept -> const char* {
    return common::enum_to_string(result).data();
}

auto Instance::Create(const vk::ApplicationInfo& appInfo, std::span<const char*> layers,
                      std::span<const char*> extensions) -> Instance {
#ifdef __APPLE__
    constexpr vk::InstanceCreateFlags ci_flags{
        vk::InstanceCreateFlagBits::eEnumeratePortabilityKHR};
#else
    constexpr vk::InstanceCreateFlags ci_flags{};
#endif

    const vk::InstanceCreateInfo instance_ci = vk::InstanceCreateInfo()
                                                   .setFlags(ci_flags)
                                                   .setPApplicationInfo(&appInfo)
                                                   .setPEnabledLayerNames(layers)
                                                   .setPEnabledExtensionNames(extensions);

    const auto instance = ::vk::createInstance(instance_ci);
    vk::detail::defaultDispatchLoaderDynamic.init(instance);
    return Instance(instance, wrapper::NoOwner{});
}

auto Instance::EnumeratePhysicalDevices() const -> std::vector<vk::PhysicalDevice> {
    auto physical_devices = handle.enumeratePhysicalDevices();
    SortPhysicalDevices(physical_devices);
    return physical_devices;
}

auto Instance::CreateDebugUtilsMessenger(
    const vk::DebugUtilsMessengerCreateInfoEXT& create_info) const -> DebugUtilsMessenger {
    vk::DebugUtilsMessengerEXT object = handle.createDebugUtilsMessengerEXT(create_info, nullptr);
    return DebugUtilsMessenger(object, handle);
}

auto Instance::CreateDebugReportCallback(
    const vk::DebugReportCallbackCreateInfoEXT& create_info) const -> DebugReportCallback {
    vk::DebugReportCallbackEXT object = handle.createDebugReportCallbackEXT(create_info, nullptr);
    return DebugReportCallback(object, handle);
}

void RAIIVKImage::SetObjectNameEXT(const char* name) const {
    SetObjectName(m_owner, m_handle.operator VkImage(), vk::ObjectType::eImage, name);
}

void RAIIVKImage::Release() const noexcept {
    if (m_handle) {
        vmaDestroyImage(m_allocator, m_handle, m_allocation);
    }
}

void Semaphore::SetObjectNameEXT(const char* name) const {
    SetObjectName(owner, handle.operator VkSemaphore(), vk::ObjectType::eSemaphore, name);
}

void RAIIVKBuffer::Flush() const {
    if (!is_coherent) {
        vmaFlushAllocation(allocator, allocation, 0, VK_WHOLE_SIZE);
    }
}

void RAIIVKBuffer::Invalidate() const {
    if (!is_coherent) {
        vmaInvalidateAllocation(allocator, allocation, 0, VK_WHOLE_SIZE);
    }
}

void RAIIVKBuffer::SetObjectNameEXT(const char* name) const {
    SetObjectName(owner, handle, vk::ObjectType::eBuffer, name);
}

void RAIIVKBuffer::Release() const noexcept {
    if (handle) {
        vmaDestroyBuffer(allocator, handle, allocation);
    }
}

void Fence::SetObjectNameEXT(const char* name) const {
    SetObjectName(owner, handle.operator VkFence(), vk::ObjectType::eFence, name);
}

auto VulkanCommandPool::Allocate(std::size_t num_buffers, vk::CommandBufferLevel level) const
    -> CommandBuffers {
    const vk::CommandBufferAllocateInfo ai{
        .commandPool = handle,
        .level = level,
        .commandBufferCount = static_cast<uint32_t>(num_buffers)};

    std::vector<vk::CommandBuffer> command_buffers(num_buffers);
    switch (const vk::Result result = owner.allocateCommandBuffers(&ai, command_buffers.data())) {
        case vk::Result::eSuccess:
            return CommandBuffers(std::move(command_buffers), owner, handle);
        case vk::Result::eErrorOutOfPoolMemory:
            return {};
        default:
            throw VulkanException(result);
    }
}

void VulkanCommandPool::SetObjectNameEXT(const char* name) const {
    SetObjectName(owner, handle.operator VkCommandPool(), vk::ObjectType::eCommandPool, name);
}

auto LogicDevice::Create(vk::PhysicalDevice physical_device,
                         const std::vector<vk::DeviceQueueCreateInfo>& queues_ci,
                         const std::vector<const char*>& enabled_extensions, const void* next)
    -> LogicDevice {
    auto device = physical_device.createDevice(vk::DeviceCreateInfo{
        .pNext = next,
        .queueCreateInfoCount = static_cast<uint32_t>(std::size(queues_ci)),
        .pQueueCreateInfos = std::data(queues_ci),
        .enabledExtensionCount = static_cast<uint32_t>(std::size(enabled_extensions)),
        .ppEnabledExtensionNames = std::data(enabled_extensions),
    });
    vk::detail::defaultDispatchLoaderDynamic.init(device);
    return LogicDevice(device, wrapper::NoOwner{});
}

auto LogicDevice::createFence(const vk::FenceCreateInfo& ci) const -> Fence {
    auto fence = handle.createFence(ci);
    return Fence{fence, handle};
}

auto LogicDevice::createSemaphore(const vk::SemaphoreCreateInfo& ci) const -> Semaphore {
    vk::Semaphore object = handle.createSemaphore(ci);
    return Semaphore(object, handle);
}
auto LogicDevice::createSemaphore() const -> Semaphore {
    auto semaphore = handle.createSemaphore(vk::SemaphoreCreateInfo{});
    return Semaphore(semaphore, handle);
}

[[nodiscard]] auto LogicDevice::createCommandPool(const vk::CommandPoolCreateInfo& ci) const
    -> VulkanCommandPool {
    return VulkanCommandPool{handle.createCommandPool(ci), handle};
}

}  // namespace render::vulkan
