module;
#include "common/log.hpp"
#include "vulkan.hpp"
module render.vulkan.common;
import :instance;
namespace {
[[nodiscard]] auto enableLayers(const bool enable_validation) -> std::vector<const char*> {
    std::vector<const char*> layers;
    if (enable_validation) {
        layers.push_back("VK_LAYER_KHRONOS_validation");
    }
    return layers;
}
constexpr auto LOG_TAG = common::logger::Module::RenderVulkan;

void removeUnavailableLayers(std::vector<const char*>& layers) {
    auto layer_properties = vk::enumerateInstanceLayerProperties();

    if (layer_properties.empty()) {
        LOG_ERROR(LOG_TAG, "Failed to query layer properties, disabling layers");
        layers.clear();
    }
    std::erase_if(layers, [&layer_properties](const char* layer) {
        const auto comp = [layer](const vk::LayerProperties& layer_property) {
            return std::strcmp(layer, layer_property.layerName.data()) == 0;
        };
        const auto it = std::ranges::find_if(layer_properties, comp);
        if (it == layer_properties.end()) {
            LOG_ERROR(LOG_TAG, "Layer {} not available, removing it", layer);
            return true;
        }
        return false;
    });
}

[[nodiscard]] auto checkExtensionsSupported(std::span<const char* const> extensions) -> bool {
    auto properties = vk::enumerateInstanceExtensionProperties();
    if (properties.empty()) {
        LOG_ERROR(LOG_TAG, "Failed to query extension properties");
        return false;
    }
    for (const char* extension : extensions) {
        const auto it = std::ranges::find_if(properties, [extension](const auto& prop) {
            return std::strcmp(extension, prop.extensionName) == 0;
        });
        if (it == properties.end()) {
            LOG_ERROR(LOG_TAG, "Required instance extension {} is not available", extension);
            return false;
        }
    }
    return true;
}

[[nodiscard]] auto requiredExtensions(core::frontend::WindowSystemType wst, bool enable_validation)
    -> std::vector<const char*> {
    std::vector<const char*> extensions;
    switch (wst) {
        case core::frontend::WindowSystemType::Headless:
            break;
#ifdef _WIN32
        case core::frontend::WindowSystemType::Windows:
            extensions.push_back(vk::KHRWin32SurfaceExtensionName);
            break;
#elif defined(__APPLE__)
        case core::frontend::WindowSystemType::Cocoa:
            extensions.push_back(vk::EXTMetalSurfaceExtensionName);
            break;
#else
        case core::frontend::WindowSystemType::X11:
            extensions.push_back(vk::KHRXlibSurfaceExtensionName);
            break;
        case core::frontend::WindowSystemType::Wayland:
            extensions.push_back(vk::KHRWaylandSurfaceExtensionName);
            break;
#endif
        default:
            LOG_ERROR(LOG_TAG, "Presentation not supported on this platform");
            break;
    }
    if (wst != core::frontend::WindowSystemType::Headless) {
        extensions.push_back(vk::KHRSurfaceExtensionName);
    }
#ifdef __APPLE__
    if (checkExtensionsSupported(std::array{vk::KHRPortabilityEnumerationExtensionName,
                                            vk::KHRGetPhysicalDeviceProperties2ExtensionName})) {
        extensions.push_back(vk::KHRPortabilityEnumerationExtensionName);
        extensions.push_back(vk::KHRGetPhysicalDeviceProperties2ExtensionName);
    }

#endif
    if (enable_validation && checkExtensionsSupported(std::array{vk::EXTDebugUtilsExtensionName})) {
        extensions.push_back(vk::EXTDebugUtilsExtensionName);
    }

    return extensions;
}

}  // namespace
namespace render::vulkan {
auto createInstance(uint32_t required_version, core::frontend::WindowSystemType wst,
                    bool enable_validation) -> Instance {
    vk::detail::defaultDispatchLoaderDynamic.init();
    auto layers = enableLayers(enable_validation);
    removeUnavailableLayers(layers);
    auto extensions = requiredExtensions(wst, enable_validation);
    const auto available_version = vk::enumerateInstanceVersion();
    if (available_version < required_version) {
        LOG_ERROR(LOG_TAG,
                  "Required Vulkan version {}.{} is not available, available version is {}.{}",
                  vk::apiVersionMajor(required_version), vk::apiVersionMinor(required_version),
                  vk::apiVersionMajor(available_version), vk::apiVersionMinor(available_version));
        throw std::runtime_error("Required Vulkan version is not available");
    }

    constexpr ::vk::ApplicationInfo appInfo{.pApplicationName = "graphics",
                                            .applicationVersion = vk::ApiVersion10,
                                            .pEngineName = "No Engine",
                                            .engineVersion = vk::ApiVersion10,
                                            .apiVersion = vk::ApiVersion13};
    return Instance::Create(appInfo, layers, extensions);
}
}  // namespace render::vulkan
