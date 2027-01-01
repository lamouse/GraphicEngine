set(LIB_NAME render_core)
add_library(${LIB_NAME} STATIC
    shader_notify.cpp
    framebuffer_config.cpp
    render_base.cpp
    render_vulkan/render_vulkan.cpp
    render_core.cpp
    vulkan_common/vulkan.hpp
    vulkan_common/vma.hpp
    vulkan_common/vma.cpp
    vulkan_common/vulkan_wrapper.cpp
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

    # render vulkan
    vulkan_common/vulkan_wrapper.ixx
    vulkan_common/vk_common_module.ixx
    render_vulkan/vk_graphics.ixx
    render_vulkan/render_vulkan.ixx
    render_vulkan/module.ixx
)

target_compile_definitions(Vulkan-HppModule PUBLIC
    VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
)

target_link_libraries(${LIB_NAME} PUBLIC common core)
target_link_libraries(${LIB_NAME} PUBLIC Vulkan::HppModule GPUOpen::VulkanMemoryAllocator)
target_include_directories(${LIB_NAME} BEFORE PUBLIC
    "$<BUILD_INTERFACE:${VULKAN_HEADERS_SOURCE_DIR}/include>"
)
