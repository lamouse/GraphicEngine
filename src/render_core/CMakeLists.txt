set(LIB_NAME render_core)
add_library(${LIB_NAME} STATIC
    shader_notify.cpp
    framebuffer_config.cpp
    render_base.cpp
    render_vulkan/render_vulkan.cpp
    render_core.cpp
    vulkan_common/vma.hpp
    vulkan_common/vma.cpp
    vulkan_common/vulkan_wrapper.cpp
    vulkan_common/vk_instance.cpp
    vulkan_common/vk_surface.cpp
    vulkan_common/vk_debug_callback.cpp
    vulkan_common/vk_device.cpp
    render_vulkan/master_semaphore.cpp
    vulkan_common/vk_memory_allocator.cpp
    render_vulkan/resource_pool.cpp
    render_vulkan/vk_command_pool.cpp
    render_vulkan/vk_state_tracker.cpp
    pipeline_dynamic_state.cpp
)

target_sources(${LIB_NAME} PUBLIC
    FILE_SET CXX_MODULES
    FILES
    graphic.ixx
    framebuffer_config.ixx
    shader_notify.ixx
    render_base.ixx
    render_core.ixx
    module.ixx
    pipeline_state.ixx
    pipeline_dynamic_state.ixx
    
    
    # render vulkan
    vulkan_common/vulkan_wrapper.ixx
    vulkan_common/vk_memory_allocator.ixx
    vulkan_common/vk_instance.ixx
    vulkan_common/vk_debug_callback.ixx
    vulkan_common/vk_surface.ixx
    vulkan_common/vk_features.ixx
    vulkan_common/vk_device.ixx
    vulkan_common/vk_common_module.ixx
    render_vulkan/master_semaphore.ixx
    render_vulkan/resource_pool.ixx
    render_vulkan/vk_command_pool.ixx
    render_vulkan/vk_state_tracker.ixx
    render_vulkan/vk_graphics.ixx
    render_vulkan/render_vulkan.ixx
    render_vulkan/module.ixx
)

if (MINGW)
    # Keep MinGW's winnt.h intrinsic declarations outside its extern "C" block in this module.
    set(_vulkan_cppm "${VULKAN_HEADERS_SOURCE_DIR}/include/vulkan/vulkan.cppm")
    file(READ "${_vulkan_cppm}" _vulkan_cppm_source)
    string(FIND "${_vulkan_cppm_source}" "#include <x86intrin.h>" _x86intrin_include)
    if (_x86intrin_include EQUAL -1)
        string(FIND "${_vulkan_cppm_source}" "module;\n\n#define VULKAN_HPP_CXX_MODULE 1" _module_anchor)
        if (_module_anchor EQUAL -1)
            message(FATAL_ERROR "Could not patch the MinGW Vulkan-Hpp module preamble")
        endif ()
        string(REPLACE
            "module;\n\n#define VULKAN_HPP_CXX_MODULE 1"
            "module;\n\n#include <x86intrin.h>\n\n#define VULKAN_HPP_CXX_MODULE 1"
            _vulkan_cppm_source
            "${_vulkan_cppm_source}"
        )
        file(WRITE "${_vulkan_cppm}" "${_vulkan_cppm_source}")
    endif ()
    unset(_vulkan_cppm)
    unset(_vulkan_cppm_source)
    unset(_x86intrin_include)
    unset(_module_anchor)
endif ()

target_compile_definitions(Vulkan-HppModule PUBLIC
    VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
)
if (WIN32)
    target_compile_definitions(Vulkan-HppModule PRIVATE VK_USE_PLATFORM_WIN32_KHR)
elseif (APPLE)
    target_compile_definitions(Vulkan-HppModule PRIVATE VK_USE_PLATFORM_METAL_EXT)
elseif (ANDROID)
    target_compile_definitions(Vulkan-HppModule PRIVATE VK_USE_PLATFORM_ANDROID_KHR)
elseif (CMAKE_SYSTEM_NAME STREQUAL "Haiku")
    target_compile_definitions(Vulkan-HppModule PRIVATE VK_USE_PLATFORM_XCB_KHR)
else ()
    target_compile_definitions(Vulkan-HppModule PRIVATE
        VK_USE_PLATFORM_XLIB_KHR
        VK_USE_PLATFORM_WAYLAND_KHR
    )
endif ()

target_link_libraries(${LIB_NAME} PUBLIC common core)
target_link_libraries(${LIB_NAME} PUBLIC Vulkan::HppModule GPUOpen::VulkanMemoryAllocator)
target_include_directories(${LIB_NAME} BEFORE PUBLIC
    "$<BUILD_INTERFACE:${VULKAN_HEADERS_SOURCE_DIR}/include>"
)
