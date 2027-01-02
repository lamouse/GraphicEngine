module;

export module render.vulkan.common:features;

import std;
import vulkan;

export namespace render::vulkan {

/// Vulkan feature structs used by the renderer.
/// A new feature only needs a new member: the extension providing it, the pNext chaining, the
/// support query and the diagnostics are all derived from the member type by reflection.
struct DeviceFeatures {
        /// The Vulkan 1.0 core features (vk::PhysicalDeviceFeatures2::features), not chained.
        vk::PhysicalDeviceFeatures core{};
        vk::PhysicalDeviceVulkan12Features vulkan12{};
        vk::PhysicalDeviceVulkan13Features vulkan13{};
        vk::PhysicalDeviceVulkan14Features vulkan14{};
        vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT extended_dynamic_state{};
        vk::PhysicalDeviceExtendedDynamicState2FeaturesEXT extended_dynamic_state2{};
        vk::PhysicalDeviceExtendedDynamicState3FeaturesEXT extended_dynamic_state3{};
        vk::PhysicalDeviceLineRasterizationFeaturesEXT line_rasterization{};
        vk::PhysicalDevicePrimitiveTopologyListRestartFeaturesEXT primitive_topology_list_restart{};
        vk::PhysicalDeviceRobustness2FeaturesEXT robustness2{};
        vk::PhysicalDeviceVertexInputDynamicStateFeaturesEXT vertex_input_dynamic_state{};
};

/// Links the feature structs into a single pNext chain and returns its root.
/// @param only_enabled skip feature structs without an enabled flag, which is required for
///        vkCreateDevice: a feature struct must not be chained without its extension.
///        Pass false to query the support of every feature struct.
auto chainFeatures(DeviceFeatures& features, bool only_enabled = true)
    -> vk::PhysicalDeviceFeatures2;

/// Queries the features supported by the physical device.
auto querySupportedFeatures(vk::PhysicalDevice physical) -> DeviceFeatures;

/// Names of the requested feature flags which aren't supported, e.g. "vulkan13.dynamicRendering".
auto unsupportedFeatures(const DeviceFeatures& requested, const DeviceFeatures& supported)
    -> std::vector<std::string>;

/// Highest core Vulkan version required by the enabled feature structs.
auto requiredApiVersion(const DeviceFeatures& features) -> std::uint32_t;

/// Extensions required by the extension feature structs of `features`.
struct FeatureExtensionSelection {
        /// Device extensions to enable.
        std::vector<const char*> extensions;
        /// Extension feature structs which the device can't provide; their flags are cleared.
        std::vector<std::string> unavailable;
};

/// Enables the extension feature structs the device can do and clears the ones it can't:
/// every supported flag of the extension feature structs is set, structs whose providing
/// extension isn't available are cleared. Versioned core feature structs
/// (vk::PhysicalDeviceVulkan*Features) are left untouched: they are the caller's requirements,
/// verify them with unsupportedFeatures(). When several extensions provide the same feature
/// (e.g. vk::EXTLineRasterizationExtensionName and vk::KHRLineRasterizationExtensionName) the
/// first supported one is selected.
/// @return the extensions to enable and the extension feature structs the device lacks.
auto enableExtensionFeatures(DeviceFeatures& features, const DeviceFeatures& supported,
                             std::span<const vk::ExtensionProperties> available_extensions)
    -> FeatureExtensionSelection;

/// Device extensions the renderer requires. Feature extensions (extended dynamic state, line
/// rasterization, ...) aren't listed here: they follow from DeviceFeatures automatically.
inline constexpr auto REQUIRED_EXTENSIONS = std::array{
    vk::EXTConservativeRasterizationExtensionName,
    vk::EXTToolingInfoExtensionName,
    vk::KHRPushDescriptorExtensionName,
    vk::KHRSwapchainExtensionName,
    vk::KHRSwapchainMutableFormatExtensionName,
};

/// Device extensions which are used when available; their absence may degrade the experience.
inline constexpr auto RECOMMENDED_EXTENSIONS = std::array{
    vk::EXTConservativeRasterizationExtensionName, vk::EXTExtendedDynamicStateExtensionName,
    vk::EXTExtendedDynamicState2ExtensionName,     vk::EXTExtendedDynamicState3ExtensionName,
    vk::EXTLineRasterizationExtensionName,         vk::EXTVertexInputDynamicStateExtensionName,
};

}  // namespace render::vulkan

// Everything below is compiled into this module: reflections stay in the translation unit which
// created them, importers only pay for the exported functions.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"

namespace render::vulkan::detail {

/// "ExtendedDynamicState2" -> "extended_dynamic_state2"
consteval auto snakeCase(std::string_view camel) -> std::string {
    std::string result;
    for (std::size_t i = 0; i < camel.size(); ++i) {
        const char c = camel[i];
        if (c >= 'A' && c <= 'Z') {
            if (i != 0) {
                result += '_';
            }
            result += static_cast<char>(c - 'A' + 'a');
        } else {
            result += c;
        }
    }
    return result;
}

/// vk::PhysicalDeviceExtendedDynamicState2FeaturesEXT -> "extended_dynamic_state2"
consteval auto featureName(std::string_view struct_name) -> std::string {
    constexpr std::string_view PREFIX = "PhysicalDevice";
    constexpr std::string_view SUFFIX = "Features";
    if (!struct_name.starts_with(PREFIX)) {
        return {};
    }
    struct_name.remove_prefix(PREFIX.size());
    const auto pos = struct_name.find(SUFFIX);
    if (pos == std::string_view::npos) {
        return {};
    }
    return snakeCase(struct_name.substr(0, pos));
}

/// "VK_EXT_extended_dynamic_state2" -> "extended_dynamic_state2"
consteval auto extensionName(std::string_view extension_name) -> std::string {
    constexpr std::string_view PREFIX = "VK_";
    if (!extension_name.starts_with(PREFIX)) {
        return {};
    }
    extension_name.remove_prefix(PREFIX.size());
    const auto pos = extension_name.find('_');
    if (pos == std::string_view::npos) {
        return {};
    }
    return std::string{extension_name.substr(pos + 1)};
}

/// vk::PhysicalDeviceVulkan13Features -> vk::ApiVersion13, 0 for feature structs which aren't
/// versioned.
consteval auto coreVersion(std::string_view struct_name) -> std::uint32_t {
    constexpr std::string_view PREFIX = "PhysicalDevice";
    constexpr std::string_view CORE = "Vulkan";
    if (!struct_name.starts_with(PREFIX)) {
        return 0;
    }
    struct_name.remove_prefix(PREFIX.size());
    if (!struct_name.starts_with(CORE)) {
        return 0;
    }
    struct_name.remove_prefix(CORE.size());
    std::uint32_t version = 0;
    bool digits = false;
    for (const char c : struct_name) {
        if (c < '0' || c > '9') {
            break;
        }
        version = version * 10 + static_cast<std::uint32_t>(c - '0');
        digits = true;
    }
    if (!digits || version < 10) {
        return 0;
    }
    // vk::PhysicalDeviceVulkan13Features is Vulkan 1.3, not 1.13.
    return vk::makeApiVersion(std::uint32_t{0}, version / 10, version % 10, std::uint32_t{0});
}

consteval auto sameType(std::meta::info lhs, std::meta::info rhs) -> bool {
    return std::meta::is_same_type(std::meta::dealias(lhs), std::meta::dealias(rhs));
}

/// True for vk::PhysicalDeviceFeatures, the Vulkan 1.0 core features. Unlike the other members
/// of DeviceFeatures it isn't chained through pNext but stored in PhysicalDeviceFeatures2::features.
consteval auto isCoreFeatures(std::meta::info type) -> bool {
    return sameType(type, ^^vk::PhysicalDeviceFeatures);
}

/// All `vk::*ExtensionName` constants, e.g. vk::EXTExtendedDynamicState2ExtensionName.
consteval auto collectExtensionInfos() -> std::meta::info {
    std::vector<std::meta::info> result;
    constexpr auto MEMBERS = std::meta::reflect_constant_array(
        std::meta::members_of(^^vk, std::meta::access_context::unchecked()));
    template for (constexpr std::meta::info member : [:MEMBERS:]) {
        if constexpr (std::meta::is_variable(member) && std::meta::has_identifier(member) &&
                      std::meta::identifier_of(member).ends_with("ExtensionName")) {
            result.push_back(member);
        }
    }
    return std::meta::reflect_constant_array(result);
}

/// Extension names of the extensions providing `FeatureStruct`, e.g.
/// vk::PhysicalDeviceLineRasterizationFeaturesEXT ->
///   vk::EXTLineRasterizationExtensionName, vk::KHRLineRasterizationExtensionName
/// Empty for the versioned core feature structs (vk::PhysicalDeviceVulkan*Features).
template <typename FeatureStruct>
consteval auto extensionNames() -> std::span<const char* const> {
    const std::string feature = featureName(std::meta::identifier_of(^^FeatureStruct));
    std::vector<const char*> result;
    if (!feature.empty()) {
        constexpr std::meta::info EXTENSIONS = collectExtensionInfos();
        template for (constexpr std::meta::info extension : [:EXTENSIONS:]) {
            constexpr const char* value = [:extension:];
            if (extensionName(value) == feature) {
                result.push_back(std::define_static_string(std::string_view{value}));
            }
        }
    }
    return std::define_static_array(result);
}

/// Compile-time description of a Vulkan device feature struct, derived by reflection from the
/// vulkan-hpp type name (e.g. vk::PhysicalDeviceExtendedDynamicState2FeaturesEXT).
template <typename FeatureStruct>
struct feature_traits {
        /// snake_case feature name, e.g. "extended_dynamic_state2" or "vulkan13".
        static constexpr const char* name = [] {
            const std::string value = featureName(std::meta::identifier_of(^^FeatureStruct));
            return std::define_static_string(std::string_view{value});
        }();

        /// Core Vulkan version of the feature struct (e.g. vk::ApiVersion13), 0 for extension
        /// feature structs.
        static constexpr std::uint32_t core_version =
            coreVersion(std::meta::identifier_of(^^FeatureStruct));

        /// Extensions which provide the features, e.g. { "VK_EXT_line_rasterization",
        /// "VK_KHR_line_rasterization" }. Empty for core feature structs.
        static constexpr std::span<const char* const> extensions = extensionNames<FeatureStruct>();
};

/// True when at least one feature flag of the feature struct is enabled.
template <typename FeatureStruct>
auto hasEnabledFeature(const FeatureStruct& value) -> bool {
    constexpr auto MEMBERS = std::meta::reflect_constant_array(std::meta::nonstatic_data_members_of(
        ^^FeatureStruct, std::meta::access_context::unchecked()));
    template for (constexpr std::meta::info member : [:MEMBERS:]) {
        constexpr auto type = std::meta::type_of(member);
        if constexpr (sameType(type, ^^vk::Bool32)) {
            if (value.[:member:] != 0) {
                return true;
            }
        }
    }
    return false;
}

auto extensionSupported(std::span<const vk::ExtensionProperties> available_extensions,
                        const char* name) -> bool {
    return std::ranges::any_of(available_extensions,
                               [name](const vk::ExtensionProperties& property) {
                                   return std::strcmp(property.extensionName, name) == 0;
                               });
}

}  // namespace render::vulkan::detail

namespace render::vulkan {

auto chainFeatures(DeviceFeatures& features, const bool only_enabled)
    -> vk::PhysicalDeviceFeatures2 {
    constexpr auto MEMBERS = std::meta::reflect_constant_array(std::meta::nonstatic_data_members_of(
        ^^DeviceFeatures, std::meta::access_context::unchecked()));
    vk::PhysicalDeviceFeatures2 root{};
    void* tail = static_cast<void*>(&root.pNext);
    template for (constexpr std::meta::info member : [:MEMBERS:]) {
        constexpr auto type = std::meta::type_of(member);
        if constexpr (detail::isCoreFeatures(type)) {
            root.features = features.[:member:];
        } else {
            auto& value = features.[:member:];
            if (!only_enabled || detail::hasEnabledFeature(value)) {
                value.pNext = nullptr;
                *static_cast<void**>(tail) = &value;
                tail = static_cast<void*>(&value.pNext);
            }
        }
    }
    return root;
}

auto querySupportedFeatures(const vk::PhysicalDevice physical) -> DeviceFeatures {
    constexpr auto MEMBERS = std::meta::reflect_constant_array(std::meta::nonstatic_data_members_of(
        ^^DeviceFeatures, std::meta::access_context::unchecked()));
    DeviceFeatures features{};
    vk::PhysicalDeviceFeatures2 root = chainFeatures(features, false);
    physical.getFeatures2(&root);
    template for (constexpr std::meta::info member : [:MEMBERS:]) {
        constexpr auto type = std::meta::type_of(member);
        if constexpr (detail::isCoreFeatures(type)) {
            features.[:member:] = root.features;
        }
    }
    return features;
}

auto unsupportedFeatures(const DeviceFeatures& requested, const DeviceFeatures& supported)
    -> std::vector<std::string> {
    constexpr auto MEMBERS = std::meta::reflect_constant_array(std::meta::nonstatic_data_members_of(
        ^^DeviceFeatures, std::meta::access_context::unchecked()));
    std::vector<std::string> missing;
    template for (constexpr std::meta::info member : [:MEMBERS:]) {
        using Struct = [:std::meta::type_of(member):];
        constexpr auto FIELDS = std::meta::reflect_constant_array(
            std::meta::nonstatic_data_members_of(^^Struct, std::meta::access_context::unchecked()));
        template for (constexpr std::meta::info field : [:FIELDS:]) {
            constexpr auto type = std::meta::type_of(field);
            if constexpr (detail::sameType(type, ^^vk::Bool32)) {
                if (requested.[:member:].[:field:] != 0 && supported.[:member:].[:field:] == 0) {
                    missing.push_back(std::string{std::meta::identifier_of(member)} + "." +
                                      std::string{std::meta::identifier_of(field)});
                }
            }
        }
    }
    return missing;
}

auto requiredApiVersion(const DeviceFeatures& features) -> std::uint32_t {
    constexpr auto MEMBERS = std::meta::reflect_constant_array(std::meta::nonstatic_data_members_of(
        ^^DeviceFeatures, std::meta::access_context::unchecked()));
    std::uint32_t version = vk::ApiVersion10;
    template for (constexpr std::meta::info member : [:MEMBERS:]) {
        using Struct = [:std::meta::type_of(member):];
        if constexpr (detail::feature_traits<Struct>::core_version != 0) {
            if (detail::hasEnabledFeature(features.[:member:])) {
                version = std::max(version, detail::feature_traits<Struct>::core_version);
            }
        }
    }
    return version;
}

auto enableExtensionFeatures(DeviceFeatures& features, const DeviceFeatures& supported,
                             std::span<const vk::ExtensionProperties> available_extensions)
    -> FeatureExtensionSelection {
    constexpr auto MEMBERS = std::meta::reflect_constant_array(std::meta::nonstatic_data_members_of(
        ^^DeviceFeatures, std::meta::access_context::unchecked()));
    FeatureExtensionSelection result;
    template for (constexpr std::meta::info member : [:MEMBERS:]) {
        using Struct = [:std::meta::type_of(member):];
        static_assert(detail::isCoreFeatures(std::meta::type_of(member)) ||
                          detail::feature_traits<Struct>::core_version != 0 ||
                          !detail::feature_traits<Struct>::extensions.empty(),
                      "Vulkan feature struct is neither versioned core nor provided by an extension");
        if constexpr (!detail::isCoreFeatures(std::meta::type_of(member)) &&
                      detail::feature_traits<Struct>::core_version == 0) {
            constexpr auto FIELDS = std::meta::reflect_constant_array(
                std::meta::nonstatic_data_members_of(^^Struct,
                                                     std::meta::access_context::unchecked()));
            const char* selected = nullptr;
            for (const char* candidate : detail::feature_traits<Struct>::extensions) {
                if (detail::extensionSupported(available_extensions, candidate)) {
                    selected = candidate;
                    break;
                }
            }
            if (selected == nullptr) {
                result.unavailable.emplace_back(detail::feature_traits<Struct>::name);
            } else {
                result.extensions.push_back(selected);
            }
            template for (constexpr std::meta::info field : [:FIELDS:]) {
                constexpr auto type = std::meta::type_of(field);
                if constexpr (detail::sameType(type, ^^vk::Bool32)) {
                    features.[:member:].[:field:] =
                        selected == nullptr ? 0 : supported.[:member:].[:field:];
                }
            }
        }
    }
    // VUID-VkPhysicalDeviceRobustness2FeaturesKHR-robustBufferAccess2-04000: robustBufferAccess2
    // may only be enabled together with the Vulkan 1.0 robustBufferAccess feature.
    if (features.robustness2.robustBufferAccess2 != 0) {
        features.core.robustBufferAccess = supported.core.robustBufferAccess;
        if (features.core.robustBufferAccess == 0) {
            features.robustness2.robustBufferAccess2 = 0;
        }
    }
    return result;
}

}  // namespace render::vulkan

#pragma GCC diagnostic pop
