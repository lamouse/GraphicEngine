module;
#include "common/log.hpp"
#include <vulkan/vulkan_core.h>
module render.vulkan.common;
import vulkan;

import :debug_callback;

namespace {
constexpr auto LOG_MODULE = common::logger::Module::RenderVulkan;

VKAPI_ATTR auto VKAPI_CALL
debugCallback(vk::DebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
              vk::DebugUtilsMessageTypeFlagsEXT /*messageType*/,
              const vk::DebugUtilsMessengerCallbackDataEXT* pCallbackData, void* /*pUserData*/)
    -> vk::Bool32 {
    switch (messageSeverity) {
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning: {
            LOG_WARN(LOG_MODULE, "validation layer: {}", pCallbackData->pMessage);
            break;
        }
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose:
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo: {
            LOG_DEBUG(LOG_MODULE, "validation layer: {}", pCallbackData->pMessage);
            break;
        }
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eError: {
            LOG_ERROR(LOG_MODULE, "validation layer: {}", pCallbackData->pMessage);
            break;
        }
        default:
            LOG_ERROR(LOG_MODULE, "validation layer unknow messageSeverity: {}",
                      pCallbackData->pMessage);
    }

    return vk::False;
}
}  // namespace

namespace render::vulkan {
auto createDebugMessenger(::vk::Instance instance) -> DebugUtilsMessenger {
    ::vk::DebugUtilsMessengerCreateInfoEXT createInfo =
        ::vk::DebugUtilsMessengerCreateInfoEXT()
            .setMessageSeverity(vk::DebugUtilsMessageSeverityFlagBitsEXT::eVerbose |
                                vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning |
                                vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo |
                                vk::DebugUtilsMessageSeverityFlagBitsEXT::eError)
            .setMessageType(vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral |
                            vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation |
                            vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance);
    createInfo.pfnUserCallback = debugCallback;
    return DebugUtilsMessenger{instance.createDebugUtilsMessengerEXT(createInfo, nullptr),
                               instance};
}
}  // namespace render::vulkan
