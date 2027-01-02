module;
#ifdef __MINGW32__
#include <x86intrin.h>
#endif
#define VK_NO_PROTOTYPES
#ifdef _WIN32
#define VK_USE_PLATFORM_WIN32_KHR
#elif defined(__APPLE__)
#define VK_USE_PLATFORM_METAL_EXT
#elif defined(__ANDROID__)
#define VK_USE_PLATFORM_ANDROID_KHR
#elif defined(__HAIKU__)
#define VK_USE_PLATFORM_XCB_KHR
#else
#define VK_USE_PLATFORM_XLIB_KHR
#define VK_USE_PLATFORM_WAYLAND_KHR
#endif

#include <vulkan/vulkan.h>

#include "common/log.hpp"
module render.vulkan.common;

import vulkan;
import :surface;

namespace {
constexpr auto LOG_MODULE = common::logger::Module::RenderVulkan;

auto wrapSurface(vk::Instance instance, const vk::Result result, const vk::SurfaceKHR surface,
                 const char* error_message) -> render::vulkan::SurfaceKHR {
    if (result != vk::Result::eSuccess) {
        LOG_ERROR(LOG_MODULE, "{}", error_message);
        throw render::vulkan::VulkanException(result);
    }
    return render::vulkan::SurfaceKHR{surface, instance};
}
}  // namespace

namespace render::vulkan {
auto createSurface(vk::Instance instance, const core::frontend::BaseWindow::WindowSystemInfo& wsi)
    -> SurfaceKHR {
#ifdef _WIN32
    if (wsi.type == core::frontend::WindowSystemType::Windows) {
        const vk::Win32SurfaceCreateInfoKHR win32_ci{
            .sType = vk::StructureType::eWin32SurfaceCreateInfoKHR,
            .pNext = nullptr,
            .flags = {},
            .hinstance = GetModuleHandle(nullptr),
            .hwnd = static_cast<HWND>(wsi.render_surface),
        };
        vk::SurfaceKHR surface{};
        const vk::Result result = instance.createWin32SurfaceKHR(&win32_ci, nullptr, &surface);
        return wrapSurface(instance, result, surface, "Failed to create Win32 surface");
    }
#elif defined(__APPLE__)
    if (wsi.type == core::frontend::WindowSystemType::Cocoa) {
        const vk::MetalSurfaceCreateInfoEXT macos_ci{
            .sType = vk::StructureType::eMetalSurfaceCreateInfoEXT,
            .pNext = nullptr,
            .flags = {},
            .pLayer = static_cast<CAMetalLayer*>(wsi.render_surface),
        };
        vk::SurfaceKHR surface{};
        const vk::Result result = instance.createMetalSurfaceEXT(&macos_ci, nullptr, &surface);
        return wrapSurface(instance, result, surface, "Failed to create Metal surface");
    }
#elif defined(__ANDROID__)
    if (wsi.type == core::frontend::WindowSystemType::Android) {
        const vk::AndroidSurfaceCreateInfoKHR android_ci{
            .sType = vk::StructureType::eAndroidSurfaceCreateInfoKHR,
            .pNext = nullptr,
            .flags = {},
            .window = reinterpret_cast<ANativeWindow*>(wsi.render_surface),
        };
        vk::SurfaceKHR surface{};
        const vk::Result result = instance.createAndroidSurfaceKHR(&android_ci, nullptr, &surface);
        return wrapSurface(instance, result, surface, "Failed to initialize Android surface");
    }
#else
    if (wsi.type == core::frontend::WindowSystemType::X11) {
        const vk::XlibSurfaceCreateInfoKHR xlib_ci{
            .sType = vk::StructureType::eXlibSurfaceCreateInfoKHR,
            .pNext = nullptr,
            .flags = {},
            .dpy = static_cast<Display*>(wsi.display_connection),
            .window = reinterpret_cast<Window>(wsi.render_surface),
        };
        vk::SurfaceKHR surface{};
        const vk::Result result = instance.createXlibSurfaceKHR(&xlib_ci, nullptr, &surface);
        return wrapSurface(instance, result, surface, "Failed to initialize Xlib surface");
    }
    if (wsi.type == core::frontend::WindowSystemType::Wayland) {
        const vk::WaylandSurfaceCreateInfoKHR wayland_ci{
            .sType = vk::StructureType::eWaylandSurfaceCreateInfoKHR,
            .pNext = nullptr,
            .flags = {},
            .display = static_cast<wl_display*>(wsi.display_connection),
            .surface = static_cast<wl_surface*>(wsi.render_surface),
        };
        vk::SurfaceKHR surface{};
        const vk::Result result = instance.createWaylandSurfaceKHR(&wayland_ci, nullptr, &surface);
        return wrapSurface(instance, result, surface, "Failed to initialize Wayland surface");
    }
#endif
    return SurfaceKHR{vk::SurfaceKHR{}, instance};
}
}  // namespace render::vulkan
