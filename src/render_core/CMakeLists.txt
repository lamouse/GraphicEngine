set(LIB_NAME render_core)
add_library(${LIB_NAME} STATIC
    shader_notify.cpp
    framebuffer_config.cpp
    render_base.cpp
    render_vulkan/render_vulkan.cpp
    render_core.cpp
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

    #render vulkan
    render_vulkan/vk_graphics.ixx
    render_vulkan/render_vulkan.ixx
    render_vulkan/module.ixx
)

target_link_libraries(${LIB_NAME} PUBLIC common core)
