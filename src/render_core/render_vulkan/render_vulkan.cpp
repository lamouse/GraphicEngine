module;
#include "common/log.hpp"
module render.vulkan.impl;
import vulkan;
import render.vulkan.common;
namespace {
constexpr auto LOG_MODULE = common::logger::Module::RenderVulkan;

constexpr auto LOG_TAG = common::logger::Module::RenderVulkan;
auto createDevice(const render::vulkan::Instance& instance, vk::SurfaceKHR surface)
    -> render::vulkan::Device {
    using namespace render::vulkan;
    auto physical = instance.EnumeratePhysicalDevices();

    for (auto device : physical) {
        vk::PhysicalDeviceProperties properties = device.getProperties();
        switch (properties.deviceType) {
            case vk::PhysicalDeviceType::eDiscreteGpu:
                LOG_INFO(LOG_TAG, "设备类型：离散 GPU（独立显卡）, 设备名称：{}",
                         std::string(properties.deviceName.data()));
                return Device(*instance, device, surface);
            case vk::PhysicalDeviceType::eIntegratedGpu:
                LOG_INFO(LOG_TAG, "设备类型：集成 GPU（如 Intel UHD）设备名称：{}",
                         std::string(properties.deviceName.data()));
                return Device(*instance, device, surface);
            case vk::PhysicalDeviceType::eVirtualGpu:
                LOG_INFO(LOG_TAG, "设备类型：虚拟 GPU（如远程渲染）设备名称：{}",
                         std::string(properties.deviceName.data()));
                return Device(*instance, device, surface);
            case vk::PhysicalDeviceType::eCpu:
                LOG_INFO(LOG_TAG, "设备类型：CPU（软件模拟）设备名称：{}",
                         std::string(properties.deviceName.data()));
                return Device(*instance, device, surface);
            default:
                LOG_INFO(LOG_TAG, "设备类型：未知");
                return Device(*instance, device, surface);
                break;
        }
    }
    throw std::runtime_error("no gpu device select");
}
}  // namespace

namespace render::vulkan {
// TODO add setting
RendererVulkan::RendererVulkan(core::frontend::BaseWindow* window) try
    : RenderBase(window),
      m_instance(createInstance(vk::ApiVersion14, window->getWindowSystemInfo().type, true)),
      m_debug_messenger(true ? createDebugMessenger(*m_instance) : DebugUtilsMessenger{}),
      m_surface(createSurface(*m_instance, window->getWindowSystemInfo())),
      m_device(createDevice(m_instance, *m_surface)),
      m_memory_allocator(m_device),
      m_state_tracker() {
} catch (const std::exception& e) {
    LOG_ERROR(LOG_MODULE, "RendererVulkan constructor failed: {}", e.what());
    throw;
}
RendererVulkan::~RendererVulkan() {
    // void(device.getLogical().waitIdle());
}
void RendererVulkan::composite(std::span<FramebufferConfig> frame_buffers, const ImGuiFun& func) {}
}  // namespace render::vulkan
