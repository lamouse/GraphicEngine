module;
#ifdef __MINGW32__
#include <x86intrin.h>
#endif
#include "vulkan.hpp"
#include <vulkan/vulkan.h>
#include "common/log.hpp"
module render.vulkan.common;

import :surface;

namespace {
constexpr auto LOG_MODULE = common::logger::Module::RenderVulkan;
}

namespace render::vulkan {
auto createSurface(vk::Instance instance, const core::frontend::BaseWindow::WindowSystemInfo& wsi)
    -> SurfaceKHR {
    VkSurfaceKHR unsafe_surface = nullptr;

#ifdef _WIN32
    if (wsi.type == core::frontend::WindowSystemType::Windows) {
        HWND hWnd = static_cast<HWND>(wsi.render_surface);
        const VkWin32SurfaceCreateInfoKHR win32_ci{
            .sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR,
            .pNext = nullptr,
            .flags = 0,
            .hinstance = GetModuleHandle(nullptr),
            .hwnd = hWnd};
        const auto vkCreateWin32SurfaceKHR = reinterpret_cast<PFN_vkCreateWin32SurfaceKHR>(
            instance.getProcAddr("vkCreateWin32SurfaceKHR"));
        if (!vkCreateWin32SurfaceKHR ||
            vkCreateWin32SurfaceKHR(instance, &win32_ci, nullptr, &unsafe_surface) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create Win32Surface surface");
        }
        return SurfaceKHR{unsafe_surface, instance};
    }
#elif defined(__APPLE__)
    if (wsi.type == core::frontend::WindowSystemType::Cocoa) {
        const VkMetalSurfaceCreateInfoEXT macos_ci = {
            .sType = VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT,
            .pNext = nullptr,
            .pLayer = static_cast<const CAMetalLayer*>(wsi.get_surface),
        };
        auto result = vkCreateMetalSurfaceEXT(instance, &macos_ci, nullptr, &unsafe_surface);
        if (result != VK_SUCCESS) {
            LOG_ERROR(LOG_MODULE, "Failed to initialize Metal surface");
            throw std::runtime_error("Failed to create Metal surface");
        }
        return SurfaceKHR{unsafe_surface, instance};
    }
#elif defined(__ANDROID__)
    if (window_info.type == Core::Frontend::WindowSystemType::Android) {
        const VkAndroidSurfaceCreateInfoKHR android_ci{
            VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR, nullptr, 0,
            reinterpret_cast<ANativeWindow*>(window_info.render_surface)};
        const auto vkCreateAndroidSurfaceKHR = reinterpret_cast<PFN_vkCreateAndroidSurfaceKHR>(
            dld.vkGetInstanceProcAddr(*instance, "vkCreateAndroidSurfaceKHR"));
        if (!vkCreateAndroidSurfaceKHR ||
            vkCreateAndroidSurfaceKHR(*instance, &android_ci, nullptr, &unsafe_surface) !=
                VK_SUCCESS) {
            LOG_ERROR(LOG_MODULE, "Failed to initialize Android surface");
            throw vk::Exception(VK_ERROR_INITIALIZATION_FAILED);
        }
    }
#else
    if (wsi.type == core::frontend::WindowSystemType::X11) {
        const VkXlibSurfaceCreateInfoKHR xlib_ci{VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR,
                                                 nullptr, 0,
                                                 static_cast<Display*>(wsi.display_connection),
                                                 reinterpret_cast<Window>(wsi.render_surface)};
        const auto vkCreateXlibSurfaceKHR = reinterpret_cast<PFN_vkCreateXlibSurfaceKHR>(
            instance.getProcAddr("vkCreateXlibSurfaceKHR"));
        if (!vkCreateXlibSurfaceKHR ||
            vkCreateXlibSurfaceKHR(instance, &xlib_ci, nullptr, &unsafe_surface) != VK_SUCCESS) {
            LOG_ERROR(LOG_MODULE, "Failed to initialize Xlib surface");
            throw VulkanException(vk::Result::eErrorInitializationFailed);
        }
    }
    if (wsi.type == core::frontend::WindowSystemType::Wayland) {
        const VkWaylandSurfaceCreateInfoKHR wayland_ci{
            VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR, nullptr, 0,
            static_cast<wl_display*>(wsi.display_connection),
            static_cast<wl_surface*>(wsi.render_surface)};
        const auto vkCreateWaylandSurfaceKHR = reinterpret_cast<PFN_vkCreateWaylandSurfaceKHR>(
            instance.getProcAddr("vkCreateWaylandSurfaceKHR"));
        if (!vkCreateWaylandSurfaceKHR ||
            vkCreateWaylandSurfaceKHR(instance, &wayland_ci, nullptr, &unsafe_surface) !=
                VK_SUCCESS) {
            LOG_ERROR(LOG_MODULE, "Failed to initialize Wayland surface");
            throw VulkanException(vk::Result::eErrorInitializationFailed);
        }
    }
#endif
    return SurfaceKHR{unsafe_surface, instance};
}
}  // namespace render::vulkan
